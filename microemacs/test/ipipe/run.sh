#!/bin/bash
# Runs the ipipe terminal emulation tests, see README.md. From anywhere:
#   test/ipipe/run.sh [group ...]
# Groups: scroll alt xterm claude window special (default all). MEC selects the binary, default the
# debug utf8 build. VALGRIND=1 runs mec under valgrind and reports any log with errors.

dir=$(cd "$(dirname "$0")" && pwd)
mec=${MEC:-$dir/../../src/.linux6-intel64-gcc14-debug-utf8-mec/mec}
groups=${*:-scroll alt xterm claude window special}
[ -x "$mec" ] || { echo "no mec binary: $mec" >&2; exit 2; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
python3 -I -B "$dir/mkstreams.py" "$work/streams" || exit 2

run=$mec
if [ -n "$VALGRIND" ]; then
    run="valgrind -q --leak-check=no --log-file=$work/vg-%p.log $mec"
    export RP_TIMEOUT=${RP_TIMEOUT:-90}
fi

fails=0
for g in $groups; do
    echo "== $g"
    case $g in
    scroll|alt|xterm|claude)
        python3 -I -B "$dir/replay.py" "$run" "$work/streams/$g"/*.raw || fails=$((fails+1)) ;;
    window)
        # a selection shown in a window, so the window line pointers are exercised
        python3 -I -B "$dir/replay.py" --window "$run" "$work/streams/scroll/"{il_region,claude_like}.raw \
            "$work/streams/alt/"{basic,scroll,twice,again}.raw "$work/streams/xterm/"{rep_wrap,ris,vim_like}.raw \
            || fails=$((fails+1)) ;;
    special)
        python3 -I -B "$dir/special.py" "$run" || fails=$((fails+1)) ;;
    *)
        echo "unknown group $g" >&2; fails=$((fails+1)) ;;
    esac
done
if [ -n "$VALGRIND" ]; then
    for f in "$work"/vg-*.log; do
        [ -s "$f" ] && { echo "valgrind errors:"; cat "$f"; fails=$((fails+1)); }
    done
fi
echo "== $( [ $fails = 0 ] && echo "all passed" || echo "$fails group(s) failed")"
exit $((fails != 0))
