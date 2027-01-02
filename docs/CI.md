# CI

Every pull request is built and compared with the original game. That happens on the project's own server, because the compilers and the game are copyrighted and cannot be downloaded in GitHub's CI.

## What runs on your pull request

The server never runs scripts from a fork. The workflow, the tools and the container come from `main`. CI takes only `src/` from a fork. It is compiled, never run, in a container without network access.

1. `tools/lint.sh` refuses inline assembly and other ways to put bytes into the code by hand, in C++ and in Delphi. Pasted machine code would score 100% without decompiling anything. If the original really used assembly somewhere, a maintainer adds that line to `tools/lint_allowed.txt`. In C++ it also refuses [an address of the game that is written as a number](MATCHING.md#addresses-are-not-numbers).
2. `tools/check.sh` builds the three programs and compares every function.
3. `tools/regressions.py` compares the result with the build of the `main` commit your pull request was built on, or the last one before it. **The check fails when a function got worse.**
4. The summary shows the progress.

A pull request that only changes documentation passes without a build. Everything else outside `src/` in a fork's pull request is not tested: a maintainer does that by hand.

A branch of this repository is built with all of its changes, also in the merge queue. So source that needs a change in `tools/`, such as another compiler option, has to come from a branch here and not from a fork.

A second check, `guard`, looks at the list of changed files. Contributors can change `src/`, `docs/` and `data/spel_names.txt`, and cannot delete or rename files. Ask a maintainer when you need more.

A third, `notice`, writes a comment when you touch what someone else has [claimed](CLAIMS.md). It writes another one when you change a file that a [fragile function](MATCHING.md#fragile-functions) is in, or includes. It never blocks a pull request.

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
| `RECORD_PROGRESS` | `true` lets CI write `data/matched.txt` and the README's numbers after a build of `main`. Without it nothing is written |
| `PROGRESS_URL` | where the website takes reports, `https://vakantieracer.retrodecomps.nl/api/ingest`. Without it nothing is sent |

The steps of the build and of `guard` are shared with our other games. They are in [NL-Retro-Decomps/.github](https://github.com/NL-Retro-Decomps/.github/blob/main/docs/CI.md), and the workflows here name the commit they use. Change them there.

Automatic approval also needs the secrets `APPROVER_APP_CLIENT_ID` and `APPROVER_APP_KEY` of the project's GitHub App.

The website also needs the secret `PROGRESS_TOKEN`, the same value as the site's ingest token. `tools/publish_progress.py` sends the progress after every build of `main`; `--print` shows what it sends.

### Recording the progress

`.github/workflows/record.yml` writes `data/matched.txt` and the README's numbers after a build of `main`, once the merge queue is empty. `main` only takes pull requests, so the workflow has a deploy key of its own that may pass the rules. Everybody with write access can add a workflow on a branch, so the key is not a secret of the repository but of an environment that only `main` can use. Set it up once, in this order:

```sh
R=NL-Retro-Decomps/vakantieracer
echo '{"deployment_branch_policy":{"protected_branches":false,"custom_branch_policies":true}}' |
  gh api -X PUT repos/$R/environments/progress --input -
gh api -X POST repos/$R/environments/progress/deployment-branch-policies -f name=main

D=$(mktemp -d)
ssh-keygen -q -t ed25519 -N '' -C "$R progress" -f "$D/key"
gh repo deploy-key add "$D/key.pub" -R $R --title "Record the progress" --allow-write
gh secret set PROGRESS_DEPLOY_KEY -R $R --env progress < "$D/key"
rm -r "$D"
```

Then add **Deploy keys** to the bypass list of `main`'s ruleset (Settings, Rules, Rulesets), with "Always allow", and switch it on with `gh variable set RECORD_PROGRESS -R $R --body true`. The bypass holds for every deploy key with write access, so do not add others.
