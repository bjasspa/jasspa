<?php
// Any status: code=status (200)  loc=a Location header, e.g. with 201 it is not a redirect
$code = (int) ($_GET['code'] ?? 200);
http_response_code($code);
if(isset($_GET['loc']))
    header('Location: '.$_GET['loc']);
if(($code != 204) && ($code != 304))
{
    header('Content-Type: text/plain');
    echo "status $code\n";
}
