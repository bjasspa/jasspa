<?php
// Reports the request: method, headers, form data and uploaded files with sizes and md5s to compare with md5sum
header('Content-Type: text/plain');
$raw = file_get_contents('php://input');
echo "method: ".$_SERVER['REQUEST_METHOD']."\n";
echo "query: ".($_SERVER['QUERY_STRING'] ?? '')."\n";
if(function_exists('getallheaders'))
{
    foreach(getallheaders() as $k => $v)
        echo "header $k: $v\n";
}
echo "raw body: ".strlen($raw)." bytes, md5 ".md5($raw)."\n";
foreach($_POST as $k => $v)
    echo "post $k: ".strlen($v)." bytes, md5 ".md5($v).((strlen($v) <= 40) ? ", value $v":'')."\n";
foreach($_FILES as $k => $f)
    echo "file $k: name ".$f['name'].", size ".$f['size'].", error ".$f['error'].", md5 ".
        (is_uploaded_file($f['tmp_name']) ? md5_file($f['tmp_name']):'-')."\n";
