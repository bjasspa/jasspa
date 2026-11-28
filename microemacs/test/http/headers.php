<?php
// count=headers (1) each of len bytes (10000), ME grows its 4KB read buffer up to 64KB per line
$len = max(1,(int) ($_GET['len'] ?? 10000));
$count = max(1,(int) ($_GET['count'] ?? 1));
for($i = 1; $i <= $count; $i++)
    header("X-Test-$i: ".str_repeat(chr(ord('a')+(($i-1)%26)),$len));
header('Content-Type: text/plain');
echo "headers ok, $count of $len bytes\n";
