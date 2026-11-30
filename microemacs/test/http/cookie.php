<?php
// Sets count=<received count + 1> with a path attribute and plain=<same> with none, then lists the cookies received
$c = ((int) ($_COOKIE['count'] ?? 0)) + 1;
header("Set-Cookie: count=$c; path=/",false);
header("Set-Cookie: plain=$c",false);
header('Content-Type: text/plain');
echo "set count=$c and plain=$c\n";
echo "received: ".($_SERVER['HTTP_COOKIE'] ?? '(none)')."\n";
