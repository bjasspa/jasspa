<?php
echo "ok ", $argc - 1, "\n";
function f() {
    throw new Exception("oops");
}
f();
