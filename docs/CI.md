# CI

Every pull request is built and compared with the original game. That happens on the project's own server, because the compilers and the game are copyrighted and cannot be downloaded in GitHub's CI.

## What runs on your pull request

The server never runs scripts from a fork. The workflow, the tools and the container come from `main`. CI takes only `src/` from a fork. It is compiled, never run, in a container without network access.

1. `tools/lint.sh` refuses inline assembly and other ways to put bytes into the code by hand, in C++ and in Delphi. Pasted machine code would score 100% without decompiling anything. If the original really used assembly somewhere, a maintainer adds that line to `tools/lint_allowed.txt`.
2. `tools/check.sh` builds the three programs and compares every function.
3. `tools/regressions.py` compares the result with the latest build of `main`. **The check fails when a function got worse.**
4. The summary shows the progress.

A pull request that only changes documentation passes without a build. Everything else outside `src/` in a fork's pull request is not tested: a maintainer does that by hand.

A second check, `guard`, looks at the list of changed files. Contributors can change `src/`, `docs/` and `data/spel_names.txt`, and cannot delete or rename files. Ask a maintainer when you need more.

The first time, a maintainer may have to start the checks for you. "Waiting for approval" is not an error.

## Run the same check

With the compilers in `toolchain/` and the game in `orig/` ([README](../README.md#setup)):

```sh
docker/run.sh                          # the same container as CI
DOCKER_NETWORK=none docker/run.sh      # also without network
```

To see what changed between two runs, keep a copy of the old `build/progress.json`:

```sh
python3 -I tools/regressions.py old.json build/progress.json
```

## For maintainers

The build needs two self-hosted runners, labelled `vakantieracer` (pull requests) and `vakantieracer-main` (`main` and the merge queue), and these repository variables:

| Variable | Meaning |
|---|---|
| `VAKANTIE_TOOLCHAIN` | the folder with `vs6sp3` and `delphi5` on the server. Without it the build is skipped |
| `VAKANTIE_ORIG` | the folder with `spel.dat`, `VRacer.exe` and `Menu.exe` |
| `MAINTAINERS` | who may change every file |
| `AUTO_APPROVE_USERS` | whose pull requests are approved automatically once `guard` passes |

Automatic approval also needs the secrets `APPROVER_APP_CLIENT_ID` and `APPROVER_APP_KEY` of the project's GitHub App.
