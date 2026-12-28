#!/bin/sh
# hktest_comment header
# hktest_comment_cont hktest_indent
hktest_code_a=1 # hktest_comment one
hktest_code_b="# hktest_string_a"; hktest_code_c=1
hktest_code_d='# hktest_string_b'; hktest_code_e=1
hktest_code_f="hktest_string_c \" # hktest_string_d"; hktest_code_g=1
hktest_code_h=${#hktest_code_a}; hktest_code_i=$#
hktest_code_j='\'; hktest_code_k=1

hktest_func_one() {
    hktest_body_one=$1
    if [ "$1" = "a" ]; then
        echo "$hktest_body_one"
    elif [ "$1" = "b" ]; then
        echo b
    else
        echo c
    fi
}

hktest_func_two()
{
    hktest_body_two=$1
    for i in a b; do
        echo $i $hktest_body_two
    done
    while [ $# -gt 0 ]
    do
        case $1 in
            -a) shift;;
            *) break;;
        esac
    done
}

cat <<EOF
it's hktest_string_h " # `
EOF
hktest_code_n=1
cat <<-'END'
don't hktest_string_i
END
hktest_func_three() {
    if true; then
        cat <<SQL
  don't hktest_string_j
if hktest_string_k
SQL
        while read hktest_code_o; do
            echo $hktest_body_three
        done <<-"_My.End"
it's hktest_string_l
SQL_
	_My.End
    fi
    hktest_code_p=$((1 << SHIFT))
}
hktest_code_l=$((1 << 2)) # hktest_comment shift
hktest_code_m=1
hktest_func_one "$hktest_code_a"
