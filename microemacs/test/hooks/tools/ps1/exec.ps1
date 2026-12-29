Write-Output "ok $($args.Count)"
function f {
    throw "oops"
}
f
