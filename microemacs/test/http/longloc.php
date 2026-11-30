<?php
// Redirects to small.php with an absolute Location of about len bytes (3000), ME refuses 2048 or more
$len = max(100,(int) ($_GET['len'] ?? 3000));
$scheme = (!empty($_SERVER['HTTPS']) && ($_SERVER['HTTPS'] != 'off')) ? 'https':'http';
$loc = "$scheme://".$_SERVER['HTTP_HOST'].rtrim(dirname($_SERVER['SCRIPT_NAME']),'/').'/small.php?pad=';
$loc .= str_repeat('x',max(0,$len-strlen($loc)));
header("Location: $loc",true,302);
