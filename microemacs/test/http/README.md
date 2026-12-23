# http test scripts

PHP scripts for testing ME's http client. Copy this directory to the web server, e.g.
`/var/www/html/metest/`, so the base URL is `http://localhost/metest/`. The same URLs work over
https if mod_ssl is enabled. A self-signed certificate then fails with -18 unless `%http-flags` contains `i`.
If PHP runs under php-fpm rather than mod_php, Apache may refuse the very long header tests and
drop the `Authorization` header before PHP sees it, failures that are Apache's, not ME's.

Restart ME before changing `%sock-send-timeout` or `%sock-recv-timeout`, they are read once.

Upload tests need local files, any content, given to `%http-post-file` or `%http-post-form` as an
absolute path:

| File | Size |
|---|---|
| `upload-empty.bin` | 0 |
| `upload-100k.bin` | 102400 |
| `upload-1m.bin` | 1048576 |

e.g. `head -c 1048576 /dev/urandom > upload-1m.bin`. Compare the md5 `echo.php` reports with
`md5sum`.

## Running the tests

`httptest.emf` runs the tests below in mec, with no terminal, and `run.sh` drives it. From the source
root, with the upload files in the current directory:

    test/http/run.sh [group ...]

The groups are `apache tls auth limit slow 8081 timeout raw ipipe hdrvars cookies`, all by default, each in a fresh
mec with a scratch `HOME`. It prints PASS or FAIL for each test, and the http console for a failure.
`MEC` selects the binary, the default is the debug mec in `src/`. `HTTEST_HOST` is the Apache
server's host, default `localhost`, e.g. `HTTEST_HOST=shelob test/http/run.sh`. It starts
`rawserver.php` on 127.0.0.1:8080 if nothing is listening there, so the raw tests need a local PHP.
To use one on another machine instead, start it there with `php rawserver.php 8080 0.0.0.0` and set
`HTTEST_RAW`, e.g. `HTTEST_RAW=shelob:8080`; the refused connection tests still use 127.0.0.1.

The tests check `$result`, the HTTP status or a negative error code as documented with `find-file`,
and that `find-file` fails when the request does.

The `hdrvars` group checks the `:http-*` buffer variables of `find-file` and `ipipe-find-file` bit
0x400 against `rawserver.php`'s `/headers` (case, padding, repeats, folding, bytes), a redirect, an
interim response, a 404, a body failure, a refused connection, and that a load without the bit,
including `read-file` of the same URL, sets none.

The `cookies` group checks the cookie jar, `find-file` bits 0x800 (send) and 0x1000 (store), against
`rawserver.php`'s `/setcookie` as `127.0.0.1` and as `localhost`, the same server under two host names,
so it needs the local raw server. It checks the bits alone and together, the `/cookies` registry
values, empty values, `Max-Age` and `Expires` (stored, removing, the day stored), expired and
malformed jar values, `Secure` over http, default and given paths with longest first and whole
segment matching, a foreign `Domain`, the two hosts apart, redirects between them, `insert-file`
with bits 0x400 and 0x1800, a `file-op` copy and `ipipe-find-file`. Domain matching between a host
and its parent domains needs names with two dots, which a local test cannot rely on.

The `ipipe` group, and the `ipipe` tests in `tls` and `timeout`, load with `ipipe-find-file` and wait
for the last `$buffer-ipipe` call with `0 command-wait`, up to 30 seconds. The wait runs the event
loop, which takes the end of stdin as the terminal gone, so `run.sh` holds stdin open. Besides each
load's text, `$result` and `$buffer-ipipe-flags`, they check that the command returns before the load
ends, several loads at once, `ipipe-kill`, killing the buffer while it loads, a second
`ipipe-find-file` of a loading URL, that the `i` and `I` marks of every call hold the new text, and
that a load saves the same bytes with the same line count, line ends, modes, encoding and file hook
as `find-file` of the same URL, as text and in `binary` and `rbin` modes with chunks that split their
lines. Bytes held to detect the encoding are checked with pauses from `/parts`: the start of a first
non-ASCII character cut by a pause waits for the rest instead of deciding on a code page, and held
bytes come through intact when a local file is loaded during the pause and when the connection drops.

## Scripts

| Script | Parameters | Response |
|---|---|---|
| `small.php` | | `small page ok`, the body arrives with the header |
| `lines.php` | `n` (1000), `mode` chunked/length/close, `flush` lines per write (100), `delay` ms | n numbered 64 byte lines then `END <n> lines`, close adds `Connection: close` but Apache still chunks |
| `slow.php` | `before` s, `beats`, `interval` ms (1000), `beat` dot/nl | heartbeats then `slow page ok` |
| `status.php` | `code` (200), `loc` | `status <code>`, no body for 204/304 |
| `redirect.php` | `n` (3), `type` rel/root/abs, `code` (302), `body` 0/1, `loop=1` | n redirects then `redirect chain done` |
| `longloc.php` | `len` (3000) | redirect with an absolute Location of len bytes |
| `headers.php` | `len` (10000), `count` (1) | count `X-Test-<i>` headers of len bytes |
| `echo.php` | | the method, request headers, form data and uploaded files with md5s |
| `cookie.php` | | sets `count=<n+1>; path=/` and `plain=<n+1>`, lists the cookies received |

## Tests

| Test | URL (after `http://localhost/metest/`) and settings | Expect |
|---|---|---|
| Small page | `small.php` | `small page ok` |
| Reuse | `small.php` twice within 4.5s | console: New, Pooling, Reusing |
| Idle close | `small.php`, wait 5s | console: Closing, idle timeout (Apache's `Keep-Alive: timeout=5` less 0.5s) |
| Content-Length | `lines.php?n=20000&mode=length` | 20000 lines then `END 20000 lines`, 1.28MB |
| Chunked | `lines.php?n=20000` | as above |
| Small chunks | `lines.php?n=2000&flush=1` | 2000 chunks of 64 bytes |
| Connection: close | `lines.php?n=20000&mode=close` | as above, console: Closing (not pooled) |
| Slow chunks | `lines.php?n=500&flush=10&delay=200` | 10s, complete |
| 204 | `status.php?code=204` | empty buffer, `$result` 204 |
| 404 | `status.php?code=404` | `status 404`, `$result` 404 |
| 201 + Location | `status.php?code=201&loc=small.php` | `status 201`, not redirected |
| Redirects | `redirect.php`, `redirect.php?type=root`, `redirect.php?type=abs` | `redirect chain done` |
| Codes | `redirect.php?code=301`, 303, 307, 308 | `redirect chain done` |
| Reuse over redirect | `redirect.php?body=0` | console: Reusing on each hop |
| Too many | `redirect.php?n=6` | "To many redirections" |
| Loop | `redirect.php?loop=1` | "Redirection loop" |
| Long Location | `longloc.php?len=2000` | `small page ok` |
| Too long Location | `longloc.php` | fails -28, "Redirect location too long" |
| Long header | `headers.php?len=10000`, then 40000 | `headers ok`, buffer grown to 16KB then 64KB |
| Many headers | `headers.php?len=3000&count=20` | `headers ok`, 60KB of header lines over several reads |
| Header line too long | `headers.php?len=70000` | fails -28, "Response header line too long" |
| Recv timeout, header | `slow.php?before=5`, `%sock-recv-timeout` 2 | fails after 2s, "Timed out waiting to read" |
| Recv timeout, body | `slow.php?beats=5&interval=3000`, `%sock-recv-timeout` 2 | fails after the first beat, an `ipipe-find-file` load completes as a body wait has no limit |
| Heartbeat | `slow.php?beats=10` | `..........` then `slow page ok` after 10s |
| Form data | `echo.php`, `%http-post-data` `a=1&b=hello` | `method: POST`, `post a: ..., value 1`, `post b: ..., value hello` |
| Post file | `echo.php`, `%http-post-file` each upload file | `header Content-Type: application/octet-stream`, `raw body: <n> bytes` and the file's md5 |
| Empty post file | `echo.php`, `%http-post-file` `upload-empty.bin` | `method: POST`, `raw body: 0 bytes` |
| Post file type | as above with `%http-header` `content-type: text/plain` | that header, matched in any case |
| Form text | `echo.php`, `%http-post-form` `\|tpurpose=assistants\|tnote=a;b=c\|` | `post purpose: ..., value assistants`, `value a;b=c` |
| Form files | `echo.php`, `%http-post-form` `\|tpurpose=x\|fdoc=upload-1m.bin;filename=curriculum.txt;type=text/plain\|fe=upload-empty.bin\|` | `file doc: name curriculum.txt, size 1048576` and its md5, `file e: ... size 0` |
| Form p values | `echo.php`, `p` items from files ending LF, CRLF, nothing and two LFs (`run.sh` makes them) | 11, 11, 11 and 6 bytes |
| Form errors | an unknown type, no `=`, an unknown option, a `*` name, with `%http-post-data`, with a `Content-Type` in `%http-header`, a missing file | `$result` -1, or -7 for the file |
| Whole body upload | `echo.php`, `%http-header` `:PUT:Content-Type: application/octet-stream`, `%http-post-file` `upload-1m.bin` | `method: PUT`, `raw body: 1048576 bytes` and the file's md5 |
| Custom method | `echo.php`, `%http-header` `:DELETE:` | `method: DELETE` |
| Extra header | `echo.php`, `%http-header` `X-Me-Test: 1` | `header X-Me-Test: 1` |
| Basic auth | `http://me:secret@localhost/metest/echo.php` | `header Authorization: Basic bWU6c2VjcmV0` |
| Close option | `echo.php`, `%http-flags` containing `C` | `header Connection: close`, console: Closing |
| Cookies | `cookie.php` twice with `find-file` bits 0x1800, the jar emptied first | second load receives `plain=1; count=1` (longer path first), the jar holds `/cookies/localhost/metest/plain` = `0000h:2` |
| Upload loop | `echo.php` with `upload-100k.bin`, repeated 200 times, as a post file and as a form | all succeed, Apache closes after 100 requests per connection (`MaxKeepAliveRequests`) and ME opens a new one |

## Raw server

Apache always answers an HTTP/1.1 request with a length or chunks, and keeps its packets tidy.
`rawserver.php` produces the responses it will not. Run it from a shell, it logs each request:

    php test/http/rawserver.php [port [address]]

It listens on `127.0.0.1:8080` by default, `0.0.0.0` as the address accepts other machines, and serves one request at a time, so `/hold` stalls
every connection. Paths take `n`, a line count (20), the lines are as `lines.php`.

| Test | URL (after `http://127.0.0.1:8080`) and settings | Expect |
|---|---|---|
| Keep-alive | `/` twice within 4.5s | `request 2 on this connection`, console: Reusing |
| Read to close | `/close?n=20000` | `END 20000 lines`, console: Closing (not pooled) |
| HTTP/1.0 | `/http10?n=20000` | `END 20000 lines`, console: Closing |
| Trickle | `/trickle?n=20` | `END 20 lines` after a few seconds, every header line and chunk split across reads |
| Split chunk lines | `/split?n=40` | `END 40 lines`, chunk size lines and terminators split 100ms apart |
| Chunk extensions | `/ext?n=200` | `END 200 lines`, sizes like `C8;name=value` |
| Trailer | `/trailer?n=20` | fails now, a trailer after the last chunk is read as its terminator, to fix in step 4 |
| Bad chunk size | `/badchunk` | fails, read failure |
| Short body | `/short` | fails, "File socket read error" |
| Extra bytes | `/extra`, then `/` | `extra page ok`, the second load is on a new connection |
| Retry | `/drop` twice within 4.5s | second: console Reusing, "Reconnecting as server closed the connection" (details logging), New, `request 1 on this connection` |
| Retry upload | as Retry with `%http-post-file` `upload-100k.bin`, then with a form | the body sent again on the new connection |
| Form format | `/echo`, a form with text, `f` with `;filename=x"y.txt;type=text/plain` and `p` parts | the request as sent: the boundary header, `name="doc"; filename="x%22y.txt"`, the part types, values without their final line end |
| No retry with form data | as Retry with `%http-post-data` `a=1` | fails -25, form data is not sent twice |
| Recv timeout | `/hold?s=5`, `%sock-recv-timeout` 2 | fails after 2s, "Timed out waiting to read" |
| Ready while busy | `ipipe-find-file` of `/hold?s=1` then a 2.7s `find-file`, `%sock-send-timeout` 2 | `hold page ok`, the late timer finds the connect done |
| Bytes | `/bytes?n=5000&chunk=7&delay=2`, in `binary` or `rbin` mode | 5000 bytes of every value, chunked 7 bytes at a time 2ms apart |
| Parts | `/parts?p=616263c3\|a96465660a&gap=1500`, with `ipipe-find-file` | `abcdef` with `é` between `c` and `d`, read as UTF-8 although the `é` is split by the 1.5s pause; `close=1` drops the connection instead of the last chunk |
| Cookie jar | `/setcookie[/path]?c=a%3D1\|b%3D2&to=URL`, bits 0x800 and 0x1000 | the `cookies` group: each `Set-Cookie` stored in or removed from `/cookies`, the page shows the `Cookie` header sent as `received: [...]`, `to` redirects |

## Apache config

`metest.conf` adds variants of `/metest/` and a second port, and the default-ssl site gives https.
To install, from the source root:

    sudo cp test/http/metest.conf /etc/apache2/conf-available/
    sudo htpasswd -cb /etc/apache2/metest.htpasswd me secret
    sudo a2enmod ssl ratelimit
    sudo a2ensite default-ssl
    sudo a2enconf metest
    sudo apache2ctl configtest && sudo systemctl reload apache2

| URL | Change |
|---|---|
| `https://localhost/metest/` | TLS with Debian's self-signed snakeoil certificate |
| `http://localhost/metest/auth/` | basic auth, user `me` password `secret` |
| `http://localhost/metest/limit/` | request bodies over 50000 bytes refused with 413 |
| `http://localhost/metest/slow/` | output at 32KB/s |
| `http://localhost:8081/metest/` | 1s keep-alive timeout, 4 requests per connection |

ME remembers the user and password given for a host (registry `/url/http/<host>`) and sends them
on every later request to it, so the auth tests use `127.0.0.1` to keep `localhost` clean. The
first of them in a session decides what is remembered.

| Test | URL and settings | Expect |
|---|---|---|
| Self-signed | `https://localhost/metest/small.php` | fails -18 |
| TLS | the same with `%http-flags` containing `i` | `small page ok` |
| TLS reuse | the same twice within 4.5s | console: Reusing |
| TLS bodies | `https://localhost/metest/lines.php?n=20000`, `&mode=length`, `&flush=1` | `END 20000 lines` |
| TLS upload | `https://localhost/metest/echo.php`, `%http-post-file` `upload-1m.bin` | the file's md5 |
| TLS upload loop | as the upload loop over https | all succeed |
| No credentials | `http://127.0.0.1/metest/auth/echo.php` | the 401 page, `$result` 401 |
| Password prompt | `http://me@127.0.0.1/metest/auth/echo.php`, `secret` at the prompt | `header Authorization: Basic bWU6c2VjcmV0` |
| Remembered | `http://127.0.0.1/metest/auth/echo.php` | as above, no prompt |
| Wrong password | `http://me:wrong@127.0.0.1/metest/auth/echo.php` | 401 (and `wrong` is now remembered) |
| User in the pool key | `http://me:secret@127.0.0.1/metest/auth/small.php`, then `http://other:pw@127.0.0.1/metest/auth/small.php` within 4.5s | the second is 401 on a New connection, not Reusing |
| Upload refused | `http://localhost/metest/limit/echo.php`, `%http-post-file` `upload-1m.bin` | the 413 page, `$result` 413, console: Closing (over loopback Apache reads and discards the rest of the body) |
| Upload allowed | the same with `%http-post-data` `a=1` | `post a: ..., value 1` |
| Rate limited | `http://localhost/metest/slow/lines.php?n=5000&mode=length` | 320KB in about 10s |
| Rate limited chunked | `http://localhost/metest/slow/lines.php?n=5000` | as above |
| Server max requests | `http://localhost:8081/metest/small.php` 5 times, each within 0.5s of the last | console: New, Reusing 3 times then Closing (Apache sends `Connection: close` on the fourth), New |
| Short idle timeout | `http://localhost:8081/metest/small.php`, wait 1s | console: Pooling with idle timeout 0.500s, then Closing |

