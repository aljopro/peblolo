#include <pebble.h>
#include "music.h"
#include "tune.h"

enum { VOLUME = 40, MELODY_VELOCITY = 90, BASS_VELOCITY = 64, WATCH_MS = 1000 };

static SpeakerNote *melody, *bass;
static SpeakerTrack tracks[2];
static AppTimer *watch;
static bool focused;

static SpeakerNote note(uint8_t midi, uint8_t waveform, uint8_t ticks, uint8_t velocity) {
  return (SpeakerNote) {
    .midi_note = midi, .waveform = waveform,
    .duration_ms = ticks * TUNE_TICK_MS, .velocity = velocity
  };
}

static void play(void) {
  if (!speaker_play_tracks(tracks, ARRAY_LENGTH(tracks), VOLUME)) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "Music did not start");
  }
}

// Stops when the watch is muted, and starts again when nothing is playing:
// after unmuting, after an interruption, or after a failed start.
static void sync(void) {
  if (!focused || !melody || !bass) return;
  if (speaker_is_muted()) {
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
  if (reason == SpeakerFinishReasonDone && focused && !speaker_is_muted()) play();
}

void music_start(void) {
  melody = malloc(tune_melody_count * sizeof *melody);
  bass = malloc(tune_bass_count * TUNE_BASS_STEPS * sizeof *bass);
  if (!melody || !bass) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "No memory for music");
    return;
  }

  for (int i = 0; i < tune_melody_count; ++i) {
    melody[i] = note(tune_melody[i].midi, SpeakerWaveformSquare,
                     tune_melody[i].ticks, MELODY_VELOCITY);
  }
  for (int i = 0; i < tune_bass_count; ++i) {
    const uint8_t root = tune_bass[i].root;
    const uint8_t steps[TUNE_BASS_STEPS] = {
      root, 0, root + 12, tune_bass[i].fifth, 0, root + 12
    };
    for (int j = 0; j < TUNE_BASS_STEPS; ++j) {
      bass[i * TUNE_BASS_STEPS + j] = note(steps[j], SpeakerWaveformTriangle, 1, BASS_VELOCITY);
    }
  }
  tracks[0] = (SpeakerTrack) { .notes = melody, .num_notes = tune_melody_count };
  tracks[1] = (SpeakerTrack) { .notes = bass, .num_notes = tune_bass_count * TUNE_BASS_STEPS };

  speaker_set_finish_callback(finished, NULL);
  focused = true;
  watch_tick(NULL);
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
  free(melody);
  free(bass);
  melody = bass = NULL;
}
