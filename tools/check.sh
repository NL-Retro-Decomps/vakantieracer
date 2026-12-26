#!/usr/bin/env bash
# Build the C++ programs, compare them with the originals and print the progress.
# Fails when a function listed in data/matched.txt no longer matches.
# Usage: tools/check.sh [--update]     --update: record new matches there and in the README
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
.venv/bin/python -I tools/build/build.py
rm -f build/spel.json build/vracer.json   # never read the report of an earlier run
for target in spel vracer; do
    tools/reccmp.sh "$target" --json "$PWD/build/$target.json" --silent > /dev/null &
done
wait
.venv/bin/python -I tools/progress.py "$@"
