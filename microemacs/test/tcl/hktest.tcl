#!/usr/bin/env tclsh
# hktest_comment header
# hktest_comment_cont hktest_indent
set hktest_code_a 1 ;# hktest_comment one
set hktest_code_b "# hktest_string_a"; set hktest_code_c 1
set hktest_code_d "hktest_string_b \" ;# hktest_string_c"; set hktest_code_e 1
set hktest_code_f #ff0000; set hktest_code_g 1
set hktest_code_h it's; set hktest_code_i \"; set hktest_code_j 1

proc hktest_func_one {a {b 1}} {
    set hktest_body_one $a
    if {$a > 1} {
        incr a
    } elseif {$a == 1} {
        set a 2
    } else {
        incr a -1
    }
    return [expr {$hktest_body_one + $a}]
}

proc hktest_func_two args {
    set hktest_body_two 1
    foreach i $args {
        switch $i {
            a {
                incr hktest_body_two
            }
            default {
                puts "hktest_string_d"
            }
        }
    }
    return $hktest_body_two
}

namespace eval hktest_item_space {
    variable hktest_body_space 1
    proc hktest_func_inner {} {
        return 1
    }
}

puts [hktest_func_one $hktest_code_a]
