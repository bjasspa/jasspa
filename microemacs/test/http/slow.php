<?php
// A slow response
//   before=seconds before anything is sent, including the header (0)
//   beats=heartbeats sent before the body (0)  interval=ms between them (1000)  beat=dot|nl (dot)
$before = max(0,(float) ($_GET['before'] ?? 0));
$beats = max(0,(int) ($_GET['beats'] ?? 0));
$interval = max(0,(int) ($_GET['interval'] ?? 1000));
$beat = (($_GET['beat'] ?? 'dot') == 'nl') ? "\n":'.';
if($before > 0)
    usleep((int) ($before*1000000));
header('Content-Type: text/plain');
while(ob_get_level() > 0)
    ob_end_flush();
for($i = 0; $i < $beats; $i++)
{
    echo $beat;
    flush();
    usleep($interval*1000);
}
echo "\nslow page ok\n";
