<?php
// A chain of n redirects ending in "redirect chain done"
//   n=redirects (3)  type=rel|root|abs Location form (rel)  code=301|302|303|307|308 (302)  body=0 for an empty body (1)
//   loop=1 redirects to itself
$n = (int) ($_GET['n'] ?? 3);
$type = $_GET['type'] ?? 'rel';
$code = (int) ($_GET['code'] ?? 302);
$body = (int) ($_GET['body'] ?? 1);
if(isset($_GET['loop']))
{
    header('Location: redirect.php?loop=1',true,$code);
    exit;
}
header('Content-Type: text/plain');
if($n <= 0)
{
    echo "redirect chain done\n";
    exit;
}
$next = 'redirect.php?n='.($n-1)."&type=$type&code=$code&body=$body";
$dir = rtrim(dirname($_SERVER['SCRIPT_NAME']),'/');
if($type == 'root')
    $next = "$dir/$next";
elseif($type == 'abs')
{
    $scheme = (!empty($_SERVER['HTTPS']) && ($_SERVER['HTTPS'] != 'off')) ? 'https':'http';
    $next = "$scheme://".$_SERVER['HTTP_HOST']."$dir/$next";
}
header("Location: $next",true,$code);
if($body)
    echo "redirecting to $next\n";
