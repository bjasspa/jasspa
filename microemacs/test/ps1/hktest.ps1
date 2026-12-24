# hktest_comment header
# hktest_comment_cont hktest_indent
${hktest_code_a} = 1 # hktest_comment one
${hktest_code_b} = "# hktest_string_a"; ${hktest_code_c} = 1
${hktest_code_d} = '# hktest_string_b'; ${hktest_code_e} = 1
${hktest_code_f} = "hktest_string_c `" # hktest_string_d"; ${hktest_code_g} = 1
${hktest_code_h} = 'C:\hktest_string_e\'; ${hktest_code_i} = 1
<# hktest_comment two don't
hktest_comment_cont three #> ${hktest_code_j} = 1
${hktest_code_k} = @"
hktest_string_f "quoted" # hktest_string_g
"@
${hktest_code_l} = 1

enum hktest_item_enum {
    hktest_code_m
}

class hktest_item_class {
    [int] $n; [void] hktest_code_n() { }
}

function hktest_func_one {
    param([int] $a)
    ${hktest_body_one} = $a
    if ($a -gt 1) {
        $a++
    } elseif ($a -eq 1) {
        $a = 2
    } else {
        $a--
    }
    return ${hktest_body_one} + $a
}

function hktest_func_two($a)
{
    ${hktest_body_two} = $a
    foreach ($i in $a) {
        Write-Host "$i"
    }
}

function Get-hktest_func_dash {
    ${hktest_body_dash} = 1
}

hktest_func_one ${hktest_code_a}
