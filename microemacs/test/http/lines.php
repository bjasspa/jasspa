<?php
// Numbered 64 byte lines then "END <n> lines"
//   n=lines (1000)  mode=chunked|length|close (chunked)  flush=lines per write (100)  delay=ms after each write (0)
// length sends a Content-Length, close sends Connection: close and no length so the body ends when the server closes
$n = max(0,(int) ($_GET['n'] ?? 1000));
$mode = $_GET['mode'] ?? 'chunked';
$flush = max(1,(int) ($_GET['flush'] ?? 100));
$delay = max(0,(int) ($_GET['delay'] ?? 0));
header('Content-Type: text/plain');
function line($i)
{
    return sprintf("%07d abcdefghijklmnopqrstuvwxyz0123456789ABCDEFGHIJKLMNOPQRS\n",$i);
}
if($mode == 'length')
{
    $s = '';
    for($i = 1; $i <= $n; $i++)
        $s .= line($i);
    $s .= "END $n lines\n";
    header('Content-Length: '.strlen($s));
    echo $s;
    exit;
}
if($mode == 'close')
    header('Connection: close');
while(ob_get_level() > 0)
    ob_end_flush();
$s = '';
for($i = 1; $i <= $n; $i++)
{
    $s .= line($i);
    if(($i % $flush) == 0)
    {
        echo $s;
        $s = '';
        flush();
        if($delay)
            usleep($delay*1000);
    }
}
echo $s."END $n lines\n";
