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

This is separate from a GitHub release and is done by hand: run `pebble login`,
then `pebble publish`. A published upload is **live immediately**, with no review.
