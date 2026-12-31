#!/bin/sh
#
# run.sh [mec] - Runs all the emulation tests, exits non-zero if any fail
#
dir=`dirname "$0"`
status=0
PYTHONDONTWRITEBYTECODE=1
export PYTHONDONTWRITEBYTECODE
for tt in emacs nano cua nedit vi comment reset
do
    echo "== $tt"
    python3 "$dir/$tt.py" "$@" || status=1
done
exit $status
