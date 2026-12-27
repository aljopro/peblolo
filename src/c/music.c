#include <pebble.h>
#include "music.h"
#include "tune.h"

enum {
  // Voices are added together and clip into static if they exceed full scale.
  // Set loudness with the velocities, and NOISE_PEAK (out of 127) for drum hits.
  // Keep VOLUME at 100: the emulator ignores it on the first play and applies it
  // on each restart, so anything lower makes the second loop quieter.
  VOLUME = 100,
  LEAD_VELOCITY = 24,
  HARMONY_VELOCITY = 16,
  BASS_VELOCITY = 22,
  KICK_VELOCITY = 36,
  SNARE_VELOCITY = 30,
  ROLL_VELOCITY = 18,
  HAT_VELOCITY = 14,
  NOISE_PEAK = 14,
  ARTICULATION_GAP_MS = 20,
  NOISE_SAMPLES = 256,
  WATCH_MS = 1000
};

static SpeakerNote *buf;
static SpeakerTrack tracks[4];
static int8_t noise_pcm[NOISE_SAMPLES];
static SpeakerSample noise_sample;
static AppTimer *watch;
static bool focused;
static bool enabled = true;

static void init_noise(void) {
  // Short, quiet LFSR hits leave space between beats, even when pitched down.
  uint16_t lfsr = 1;
  for (int i = 0; i < NOISE_SAMPLES; ++i) {
    uint16_t bit = (uint16_t)((lfsr ^ (lfsr >> 1)) & 1);
    lfsr = (uint16_t)((lfsr >> 1) | (bit << 14));
    int rem = NOISE_SAMPLES - i;
    int env = (NOISE_PEAK * rem * rem) / (NOISE_SAMPLES * NOISE_SAMPLES);
    noise_pcm[i] = (int8_t)((lfsr & 1) ? env : -env);
  }
  noise_sample = (SpeakerSample) {
    .data = noise_pcm,
    .num_bytes = sizeof noise_pcm,
    .format = SpeakerPcmFormat_8kHz_8bit,
    .base_midi_note = TUNE_DRUM_SNARE,
    .loop = false
  };
}

static SpeakerNote note_ms(uint8_t midi, uint8_t waveform, uint16_t duration_ms, uint8_t velocity) {
  return (SpeakerNote) {
    .midi_note = midi, .waveform = waveform,
    .duration_ms = duration_ms, .velocity = velocity
  };
}

static int expanded_count(const TuneNote *src, int n) {
  int count = n;
  for (int i = 0; i + 1 < n; ++i) {
    if (src[i].midi && src[i + 1].midi == src[i].midi &&
        src[i].ticks * TUNE_TICK_MS > ARTICULATION_GAP_MS) {
      ++count;
    }
  }
  return count;
}

static SpeakerNote *fill_melodic(SpeakerNote *dst, const TuneNote *src, int n,
                                 uint8_t waveform, uint8_t velocity) {
  for (int i = 0; i < n; ++i) {
    const uint8_t midi = src[i].midi;
    const uint16_t dur = (uint16_t)(src[i].ticks * TUNE_TICK_MS);
    if (midi && i + 1 < n && src[i + 1].midi == midi && dur > ARTICULATION_GAP_MS) {
      *dst++ = note_ms(midi, waveform, (uint16_t)(dur - ARTICULATION_GAP_MS), velocity);
      *dst++ = note_ms(0, waveform, ARTICULATION_GAP_MS, 0);
    } else {
      *dst++ = note_ms(midi, waveform, dur, midi ? velocity : 0);
    }
  }
  return dst;
}

static uint8_t drum_velocity(uint8_t midi) {
  switch (midi) {
    case TUNE_DRUM_KICK:  return KICK_VELOCITY;
    case TUNE_DRUM_SNARE: return SNARE_VELOCITY;
    case TUNE_DRUM_ROLL:  return ROLL_VELOCITY;
    case TUNE_DRUM_HAT:   return HAT_VELOCITY;
    default:              return 0;
  }
}

static SpeakerNote *fill_drums(SpeakerNote *dst) {
  for (int r = 0; r < TUNE_DRUM_REPEATS; ++r) {
    for (int i = 0; i < tune_drums_count; ++i) {
      const uint8_t midi = tune_drums[i].midi;
      const uint16_t dur = (uint16_t)(tune_drums[i].ticks * TUNE_TICK_MS);
      *dst++ = note_ms(midi, SpeakerWaveformSquare, dur, drum_velocity(midi));
    }
  }
  return dst;
}

static void play(void) {
  if (!speaker_play_tracks(tracks, ARRAY_LENGTH(tracks), VOLUME)) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "Music did not start");
  }
}

// Stops when turned off or the watch is muted, and starts again when nothing is playing:
// after turning it on or unmuting, after an interruption, or after a failed start.
static void sync(void) {
  if (!focused || !buf) return;
  if (!enabled || speaker_is_muted()) {
    if (speaker_get_status() != SpeakerStatusIdle) speaker_stop();
  } else if (speaker_get_status() == SpeakerStatusIdle) {
    play();
  }
}

// The system has no mute-changed event, so look once a second.
static void watch_tick(void *unused) {
  (void)unused;
  sync();
  watch = app_timer_register(WATCH_MS, watch_tick, NULL);
}

// A note sequence cannot loop by itself. Only a natural end restarts it here;
// sync() handles the other reasons.
static void finished(SpeakerFinishReason reason, void *context) {
  (void)context;
  if (reason == SpeakerFinishReasonDone && focused && enabled &&
      !speaker_is_muted()) play();
}

void music_start(void) {
  init_noise();
  const int n0 = expanded_count(tune_lead, tune_lead_count);
  const int n1 = expanded_count(tune_harmony, tune_harmony_count);
  const int n2 = expanded_count(tune_bass, tune_bass_count);
  const int n3 = tune_drums_count * TUNE_DRUM_REPEATS;
  buf = malloc((size_t)(n0 + n1 + n2 + n3) * sizeof *buf);
  if (!buf) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "No memory for music");
    return;
  }

  SpeakerNote *p0 = buf;
  SpeakerNote *p1 = fill_melodic(p0, tune_lead, tune_lead_count,
                                 SpeakerWaveformSquare, LEAD_VELOCITY);
  SpeakerNote *p2 = fill_melodic(p1, tune_harmony, tune_harmony_count,
                                 SpeakerWaveformSquare, HARMONY_VELOCITY);
  SpeakerNote *p3 = fill_melodic(p2, tune_bass, tune_bass_count,
                                 SpeakerWaveformTriangle, BASS_VELOCITY);
  fill_drums(p3);

  tracks[0] = (SpeakerTrack) { .notes = p0, .num_notes = (uint32_t)n0 };
  tracks[1] = (SpeakerTrack) { .notes = p1, .num_notes = (uint32_t)n1 };
  tracks[2] = (SpeakerTrack) { .notes = p2, .num_notes = (uint32_t)n2 };
  tracks[3] = (SpeakerTrack) { .notes = p3, .num_notes = (uint32_t)n3, .sample = &noise_sample };

  speaker_set_finish_callback(finished, NULL);
  focused = true;
  watch_tick(NULL);
}

void music_enable(bool on) {
  enabled = on;
  sync();
}

void music_focus(bool active) {
  focused = active;
  if (active) sync();
  else speaker_stop();
}

void music_stop(void) {
  focused = false;
  speaker_set_finish_callback(NULL, NULL);
  speaker_stop();
  if (watch) app_timer_cancel(watch);
  watch = NULL;
  free(buf);
  buf = NULL;
}
