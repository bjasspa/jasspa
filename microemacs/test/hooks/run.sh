#!/bin/bash
# Runs the file type hook tests, see README.md. From anywhere:
#   test/hooks/run.sh [-v] [mode ...]
#   test/hooks/run.sh tools [-v] [mode ...]
# With no modes all are run, -v also lists the checks which pass. MEC selects the binary.

dir=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$dir/../.." && pwd)
mec=${MEC:-$root/src/.linux6-intel64-gcc14-debug-utf8-mec/mec}
[ -x "$mec" ] || { echo "no mec binary: $mec" >&2; exit 2; }
if [ "$1" = "tools" ]; then
    shift
    # the tools can be kept out of the PATH in a directory of their own
    [ -f "${HOOKTOOLS:=$HOME/hooktools}/env.sh" ] && . "$HOOKTOOLS/env.sh"
    export MEC=$mec
    exec python3 "$dir/tools.py" "$@"
fi
unset HKT_FILE HKT_ONLY HKT_VERBOSE
[ "$1" = "-v" ] && { export HKT_VERBOSE=1; shift; }
[ $# -gt 0 ] && export HKT_ONLY="$*"

export HKT_ROOT=$root/test/ HKT_WORK
HKT_WORK=$(mktemp -d)/
trap 'rm -rf "$HKT_WORK"' EXIT
mkdir "$HKT_WORK/user" "$HKT_WORK/new"
# with a registry of its own the user is not a new one, so newuser.erf does not change the hook defaults
echo '"user-name" = "HK Test"' > "$HKT_WORK/user/hktest.erf"
export MENAME=hktest MEUSERPATH=$HKT_WORK/user MEPATH=$root/macros TERM=${TERM:-xterm}

# mec ignores SIGTERM, macOS has no timeout command
limit=
command -v timeout > /dev/null && limit="timeout -s KILL 60 "
export HKT_CMD="$limit\"$mec\" -p \"@$dir/hooks\""
"$mec" -p "@$dir/hooks" < /dev/null 2>&1 > /dev/null | tr -d '\r'
exit ${PIPESTATUS[0]}
