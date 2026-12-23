#!/bin/bash
# Runs the ME http client tests in httptest.emf, see README.md. From the source root:
#   test/http/run.sh [group ...]
# Groups: apache tls auth limit slow 8081 timeout raw ipipe hdrvars cookies (default all). MEC selects the binary, the
# upload-*.bin files are looked for in the current directory. Uses a scratch HOME so the user's
# own setup is not loaded or changed, and starts rawserver.php on 8080 if nothing listens there.
# HTTEST_HOST is the Apache server's host (localhost). HTTEST_RAW is the rawserver.php host:port
# (127.0.0.1:8080), when set it is not started, run it there with: php rawserver.php 8080 0.0.0.0

dir=$(cd "$(dirname "$0")" && pwd)
mec=${MEC:-$dir/../../src/.linux6-intel64-gcc14-debug-utf8-mec/mec}
groups=${*:-apache tls auth limit slow 8081 timeout raw ipipe hdrvars cookies}
host=${HTTEST_HOST:-localhost}
home=$(mktemp -d)
# stdin is held open, ipipe-find-file tests wait in the event loop which treats the end of stdin as the terminal gone
exec 3< <(exec sleep 3600)
hold=$!
trap 'rm -rf "$home"; [ -n "$raw" ] && kill $raw; kill $hold' EXIT

# text files for post form values, the final line end is not part of a p value
printf 'hello world\n' > "$home/p-lf.txt"
printf 'hello world\r\n' > "$home/p-crlf.txt"
printf 'hello world' > "$home/p-none.txt"
printf 'hello\n\n' > "$home/p-two.txt"
# the bytes an ipipe-find-file load of rawserver.php's /parts must save
printf 'x\303\251y\nend\n' > "$home/held-reused.out"
printf 'x\303\251y\n' > "$home/held-failed.out"

raw=
rawaddr=${HTTEST_RAW:-127.0.0.1:8080}
if (exec 3<>/dev/tcp/${rawaddr%:*}/${rawaddr##*:}) 2>/dev/null; then
    :
elif [ -n "$HTTEST_RAW" ]; then
    echo "nothing listening on $rawaddr, the raw tests will fail"
else
    php "$dir/rawserver.php" 8080 > "$home/rawserver.log" 2>&1 &
    raw=$!
    sleep 1
fi

# kills a hung mec after 600s, macOS has no timeout command
limit() {
    if command -v timeout >/dev/null; then
        timeout -s KILL 600 "$@"
    else
        "$@" <&0 &
        local pid=$!
        (sleep 600 & s=$!; trap 'kill $s; exit' TERM; wait $s; kill -KILL $pid) >/dev/null 2>&1 &
        local dog=$!
        wait $pid
        kill $dog 2>/dev/null
    fi
}

for g in $groups; do
    extra=
    [ "$g" = timeout ] && extra="-v %sock-recv-timeout=2 -v %sock-send-timeout=2"
    HOME=$home limit "$mec" -v %httest-group=$g -v %httest-dir=$PWD -v %httest-tmp=$home -v %httest-host=$host -v %httest-raw=$rawaddr $extra \
        -p "@$dir/httptest" <&3 2>&1 | tr '\r' '\n' | grep -v '^$'
done
