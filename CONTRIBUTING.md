# Contributing

## Setup

See [Developing](docs/DEVELOPING.md) for the tools, commands and code layout.

## Workflow

`main` is protected: every change goes through a pull request, and a PR can only
be merged when the **CI ok** check is green and the branch is up to date.

1. Create a branch: `git switch -c my-change`.
2. Make your change with tests. Before pushing, run:
   ```sh
   make check && make build
   ```
3. Push and open a PR: `gh pr create --fill`.
4. CI runs on the PR:
   - **Tests**: the host tests, the same tests with memory checks, and a check
     that the generated sprites match `art/`.
   - **Time 2 package**: builds `peblolo.pbw`, which is attached to the run.
   - **CI ok**: passes only when both of the above pass. This is the required
     check.
5. Squash-merge once it's green.

## Releasing

Releases are automatic: merging a PR that changes `version` in `package.json`
publishes it.

1. On a branch, change the version and move the "Unreleased" entries in
   `CHANGELOG.md` under it:
   ```sh
   git switch -c release/next
   npm version minor --no-git-tag-version   # or patch / major
   ```
2. Open a PR (`gh pr create --fill`) and merge it once **CI ok** is green.
3. On `main`, the **Release** workflow sees that `v<version>` does not exist yet.
   It runs CI again, then creates the `v<version>` tag and a GitHub Release with
   `peblolo.pbw` and generated notes.

Merges that don't change the version don't release anything. To retry a failed
release, re-run the workflow, or start it from the Actions tab.

### Pebble app store

The same workflow then uploads the release to
[the store listing](https://apps.repebble.com/e678ce215ff44f9faeffed97), with the
changelog section as its notes. It is **live immediately**, with no review.

The store has to trust this repository once: in the
[developer dashboard](https://appstore-api.repebble.com/dashboard), under
Settings, "Publish from GitHub Actions", add repository `aljopro/peblolo`,
workflow `release.yml` and branch `main`. No secret is stored on GitHub.

If only the store upload fails, fix the cause and use **Re-run failed jobs**.
Re-running the whole workflow does nothing, because the version is already
released.

Screenshots, icons and the description are edited in the dashboard, not here.
