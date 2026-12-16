<?php
// A raw HTTP/1.1 server for responses Apache will not produce, run:
//   php rawserver.php [port (8080)] [address (127.0.0.1), 0.0.0.0 for tests run from another machine]
// Paths, n is a line count (20), lines are as lines.php:
//   /            keep-alive page reporting the request count on the connection and the body size
//   /close?n=    no length, Connection: close, the body ends when the server closes
//   /http10?n=   an HTTP/1.0 response, no length
//   /trickle?n=  chunked, the whole response, header included, written a byte at a time
//   /split?n=    chunked, every chunk size line and terminator split across writes 100ms apart
//   /ext?n=      chunked, upper case hex sizes with chunk extensions
//   /trailer?n=  chunked with a trailer header after the last chunk
//   /continue    a 100 Continue interim response before a keep-alive page
//   /lfchunks?n= chunked with bare LF line endings in the framing
//   /chunkextra  a chunked body followed by bytes that are not part of it
//   /badchunk    an invalid chunk size
//   /short       Content-Length 2000, 1000 bytes sent then the connection closed
//   /extra       a Content-Length body followed by bytes that are not part of it
//   /drop        keep-alive page, a later request on the same connection is closed unanswered
//   /hold?s=     reads the request then sends nothing for s seconds (10)
//   /echo        the request, header and body, exactly as received
//   /longrel?len= a redirect to a relative Location of len x's (2040)
//   /bytes?n=    n bytes (5000) of every value, chunked in chunk byte pieces (1000) written delay ms apart (0)
//   /setcookie[/...]?c=&to= a Set-Cookie header for each |-separated value of c, a 302 to the URL to if given, the body is
//                the Cookie header received as received: [cookies]
//   /redirto?to= a 302 redirect to the URL to
//   /headers     awkward header lines for the :http-* buffer variables: case, padding, repeats, folding, bytes
//   /parts?p=    chunked, each |-separated hex string of p as its own chunk, gap ms apart (1500); close=1 drops the
//                connection instead of the last chunk
// Each request is logged to stdout.

$port = (int) ($argv[1] ?? 8080);
$addr = $argv[2] ?? '127.0.0.1';
$ctx = stream_context_create(['socket' => ['tcp_nodelay' => true]]);
$srv = stream_socket_server("tcp://$addr:$port",$errno,$errstr,STREAM_SERVER_BIND|STREAM_SERVER_LISTEN,$ctx);
if(!$srv)
    die("listen failed: $errstr\n");
echo "listening on http://$addr:$port/\n";

function lines($n)
{
    $s = '';
    for($i = 1; $i <= $n; $i++)
        $s .= sprintf("%07d abcdefghijklmnopqrstuvwxyz0123456789ABCDEFGHIJKLMNOPQRS\n",$i);
    return $s."END $n lines\n";
}

function head($status,$extra='',$type='text/plain')
{
    return "HTTP/1.1 $status\r\nContent-Type: $type\r\n$extra\r\n";
}

function chunks($body,$size,$fmt="%x")
{
    $s = '';
    foreach(str_split($body,$size) as $c)
        $s .= sprintf($fmt,strlen($c))."\r\n$c\r\n";
    return $s;
}

function put($s,$data,$delay=0)
{
    if(!$delay)
        return fwrite($s,$data);
    foreach(str_split($data) as $c)
    {
        fwrite($s,$c);
        usleep($delay);
    }
}

// Writes the response, returns true to keep the connection
function respond($s,$target,$nreq,$blen,$req)
{
    $u = parse_url($target);
    $q = [];
    parse_str($u['query'] ?? '',$q);
    $n = max(0,(int) ($q['n'] ?? 20));
    $ka = "Keep-Alive: timeout=5, max=100\r\n";
    $path = $u['path'] ?? '/';
    if(strncmp($path,'/setcookie/',11) == 0)
        $path = '/setcookie';
    switch($path)
    {
    case '/':
    case '/drop':
        if(($u['path'] == '/drop') && ($nreq > 1))
            return false;
        $b = "raw server ok, request $nreq on this connection, body $blen bytes\n";
        put($s,head('200 OK',"Content-Length: ".strlen($b)."\r\n$ka").$b);
        return true;
    case '/close':
        put($s,head('200 OK',"Connection: close\r\n"));
        put($s,lines($n));
        return false;
    case '/http10':
        put($s,"HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\n\r\n".lines($n));
        return false;
    case '/trickle':
        put($s,head('200 OK',"Transfer-Encoding: chunked\r\n$ka").chunks(lines($n),100)."0\r\n\r\n",2000);
        return true;
    case '/split':
        put($s,head('200 OK',"Transfer-Encoding: chunked\r\n$ka"));
        foreach(str_split(lines($n),640) as $c)
        {
            $sz = sprintf("%x",strlen($c));
            foreach([substr($sz,0,1),substr($sz,1)."\r","\n$c\r","\n"] as $p)
            {
                put($s,$p);
                usleep(100000);
            }
        }
        foreach(["0\r","\n\r","\n"] as $p)
        {
            put($s,$p);
            usleep(100000);
        }
        return true;
    case '/ext':
        put($s,head('200 OK',"Transfer-Encoding: chunked\r\n$ka").chunks(lines($n),200,"%X;name=value")."0;last\r\n\r\n");
        return true;
    case '/trailer':
        put($s,head('200 OK',"Transfer-Encoding: chunked\r\nTrailer: X-Trailer\r\n$ka").chunks(lines($n),200)."0\r\nX-Trailer: done\r\n\r\n");
        return true;
    case '/continue':
        $b = "continue page ok\n";
        put($s,"HTTP/1.1 100 Continue\r\n\r\n".head('200 OK',"Content-Length: ".strlen($b)."\r\n$ka").$b);
        return true;
    case '/lfchunks':
        $c = '';
        foreach(str_split(lines($n),200) as $p)
            $c .= sprintf("%x\n",strlen($p))."$p\n";
        put($s,head('200 OK',"Transfer-Encoding: chunked\r\n$ka").$c."0\n\n");
        return true;
    case '/chunkextra':
        put($s,head('200 OK',"Transfer-Encoding: chunked\r\n$ka").chunks(lines($n),200)."0\r\n\r\nEXTRA BYTES NOT IN THE BODY\n");
        return true;
    case '/badchunk':
        put($s,head('200 OK',"Transfer-Encoding: chunked\r\n")."zz\r\nhello\r\n0\r\n\r\n");
        return false;
    case '/short':
        put($s,head('200 OK',"Content-Length: 2000\r\n").str_repeat("x",999)."\n");
        return false;
    case '/extra':
        $b = "extra page ok\n";
        put($s,head('200 OK',"Content-Length: ".strlen($b)."\r\n$ka").$b."EXTRA BYTES NOT IN THE BODY\n");
        return true;
    case '/echo':
        put($s,head('200 OK',"Content-Length: ".strlen($req)."\r\n$ka").$req);
        return true;
    case '/setcookie':
        $h = '';
        foreach(explode('|',$q['c'] ?? '') as $c)
            if($c !== '')
                $h .= "Set-Cookie: $c\r\n";
        $b = "received: [".(preg_match('/^cookie:\s*(.*)$/mi',$req,$m) ? trim($m[1]):'')."]\n";
        if(isset($q['to']))
            put($s,head('302 Found',$h."Location: ".$q['to']."\r\nContent-Length: ".strlen($b)."\r\n$ka").$b);
        else
            put($s,head('200 OK',$h."Content-Length: ".strlen($b)."\r\n$ka").$b);
        return true;
    case '/redirto':
        $b = "redirecting\n";
        put($s,head('302 Found',"Location: ".($q['to'] ?? '/')."\r\nX-Redirect: yes\r\nContent-Length: ".strlen($b)."\r\n$ka").$b);
        return true;
    case '/headers':
        $b = "headers ok\n";
        $h = "X-Mixed-CASE:   padded value \t\r\n".
             "X-Multi: one\r\nX-Multi: two\r\n".
             "X-Folded: first\r\n \t second part\r\n".
             "Set-Cookie: a=1; Expires=Wed, 21 Oct 2026 07:28:00 GMT\r\nSet-Cookie: b=2\r\n".
             "X-Empty:\r\n".
             "X-Latin: caf\xe9\r\nX-Utf8: caf\xc3\xa9\r\n".
             "Bad Header: ignored\r\n".
             "X-Ctl: a\x01b\r\n".
             "Status: 999 bogus\r\n";
        put($s,head('200 OK',$h."Content-Length: ".strlen($b)."\r\n$ka").$b);
        return true;
    case '/parts':
        put($s,head('200 OK',"Transfer-Encoding: chunked\r\n$ka"));
        $g = max(0,(int) ($q['gap'] ?? 1500))*1000;
        foreach(explode('|',$q['p'] ?? '') as $i => $h)
        {
            if($i)
                usleep($g);
            $c = hex2bin($h);
            put($s,sprintf("%x\r\n",strlen($c))."$c\r\n");
        }
        if(!empty($q['close']))
            return false;
        put($s,"0\r\n\r\n");
        return true;
    case '/bytes':
        $b = '';
        for($i = 0, $l = max(0,(int) ($q['n'] ?? 5000)); $i < $l; $i++)
            $b .= chr((($i*37)+($i >> 8)) & 255);
        put($s,head('200 OK',"Transfer-Encoding: chunked\r\n$ka",'application/octet-stream'));
        $d = max(0,(int) ($q['delay'] ?? 0))*1000;
        foreach(str_split($b,max(1,(int) ($q['chunk'] ?? 1000))) as $c)
        {
            put($s,sprintf("%x\r\n",strlen($c))."$c\r\n");
            if($d)
                usleep($d);
        }
        put($s,"0\r\n\r\n");
        return true;
    case '/longrel':
        $b = "redirecting\n";
        put($s,head('302 Found',"Location: ".str_repeat('x',max(1,(int) ($q['len'] ?? 2040)))."\r\nContent-Length: ".strlen($b)."\r\n$ka").$b);
        return true;
    case '/hold':
        sleep(max(0,(int) ($q['s'] ?? 10)));
        $b = "hold page ok\n";
        put($s,head('200 OK',"Content-Length: ".strlen($b)."\r\n$ka").$b);
        return true;
    }
    $b = "not found\n";
    put($s,head('404 Not Found',"Content-Length: ".strlen($b)."\r\n$ka").$b);
    return true;
}

$conns = [];
for(;;)
{
    $r = [$srv];
    foreach($conns as $c)
        $r[] = $c['s'];
    $w = $e = null;
    if(stream_select($r,$w,$e,null) === false)
        break;
    foreach($r as $s)
    {
        if($s === $srv)
        {
            if(($c = stream_socket_accept($srv,0)) !== false)
                $conns[(int) $c] = ['s' => $c,'buf' => '','reqs' => 0];
            continue;
        }
        $id = (int) $s;
        $d = fread($s,65536);
        if(($d === '') || ($d === false))
        {
            if(feof($s))
            {
                echo "conn $id closed by client\n";
                fclose($s);
                unset($conns[$id]);
            }
            continue;
        }
        $conns[$id]['buf'] .= $d;
        while(($p = strpos($conns[$id]['buf'],"\r\n\r\n")) !== false)
        {
            $hdr = substr($conns[$id]['buf'],0,$p);
            $blen = preg_match('/^content-length:\s*(\d+)/mi',$hdr,$m) ? (int) $m[1]:0;
            if(strlen($conns[$id]['buf']) < ($p+4+$blen))
                break;
            $req = substr($conns[$id]['buf'],0,$p+4+$blen);
            $conns[$id]['buf'] = substr($conns[$id]['buf'],$p+4+$blen);
            $nreq = ++$conns[$id]['reqs'];
            $parts = explode(' ',strtok($hdr,"\r\n"));
            $target = $parts[1] ?? '/';
            echo "conn $id request $nreq: ".($parts[0] ?? '?')." $target, body $blen bytes\n";
            if(!respond($s,$target,$nreq,$blen,$req))
            {
                echo "conn $id closed by server\n";
                fclose($s);
                unset($conns[$id]);
                break;
            }
        }
    }
}
