# Claims

A claim tells the others what you are working on, so two people don't do the same work. It is a courtesy: nobody is stopped from opening a pull request, and you can contribute without claiming. [The website](https://vakantieracer.retrodecomps.nl/claims) shows who has what.

## Once: save your token

1. Sign in with GitHub on [the website](https://vakantieracer.retrodecomps.nl/tokens) and make a token. It can only manage your claims, and you can withdraw it there.
2. Run `python3 -I tools/claim.py login` **yourself, in a terminal**, and paste it. Don't give it to your AI assistant: a chat is kept. The command saves it outside the repository, and your assistant can then claim without seeing it.

Each game's website has its own tokens.

## Every time

```sh
git switch -c my-branch                                    # first, so the claim knows your branch
python3 -I tools/claim.py take src/spel/game/gm_clock.cpp  # a file, with the functions in it that still need work
python3 -I tools/claim.py take spel:0x4773c0 spel:0x477500 # functions
python3 -I tools/claim.py take spel:0x4773c0-0x477500      # everything left to do in a range
python3 -I tools/claim.py free --count 3                   # something that nobody has
python3 -I tools/claim.py list                             # who has what, with the numbers of the claims
python3 -I tools/claim.py renew                            # another day for all your claims
python3 -I tools/claim.py release 12                       # let go of claim 12, or --all
```

Every function matches now, and a function that matches can't be claimed. So claim the files you are going to change, also outside `src/`: in the port, the tools or the documentation. Claims of functions are for when something stops matching.

This game has three programs that use the same addresses, so a function has the name of its program before it: `spel:`, `menu:` or `vracer:`.

What you ask for in one command, you get completely or not at all. When someone else has a part, the command says who and until when, and you choose something else or ask them.

## The rules

- **How much:** 3 claims at a time, with 200 functions together. All loose functions of one command are one claim; every range and every file is one of its own.
- **How long:** 24 hours, or `--hours` up to 168 (7 days). `renew` gives another day.
- **With a pull request:** a claim stays as long as the pull request from its branch is open. It remembers the branch you were on. Started on `main`? Make the branch and run `renew` from it.
- **The end:** when its time is up, or by itself when all the functions in it match. Release it when you stop earlier.
- **Files:** a function and a file have one owner, except a header. Several people can claim the same header, and `list` shows who.

## On your pull request

A comment appears when a pull request touches what someone else has claimed. It doesn't block anything: talk to each other. There is no comment when the website is down.

## When something goes wrong

| Message | What to do |
|---|---|
| `There is no token in ...` | Save your token, as above |
| `This needs a token that works` | It was withdrawn, or is for another game's website. Make a new one |
| `... did not answer` | Go on without a claim |

Scripts can use `--json` and the exit code: 0 done, 1 refused, 2 wrong usage or no token, 3 no answer. On a computer where several people or assistants work, give each its own token file with `CLAIM_TOKEN_FILE`.
