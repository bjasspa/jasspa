/* hktest_comment header
 * hktest_comment_cont hktest_indent
 */
#set page(paper: hktest_code_0) // hktest_comment one don't
#let hktest_code_a = "// hktest_string_a \" b"; #let hktest_code_b = 1
= hktest_item_one

hktest_body_one it's text, see https://typst.app/hktest_code_c and `hktest_string_b //` more hktest_code_d

== hktest_item_two

hktest_body_two $ hktest_string_c $ hktest_code_e /* hktest_comment two */ hktest_code_f
#let f(a) = {
    let b = a // hktest_comment three
    (
        b,
        1
    )
}
#table(
    columns: 2,
    [a], [b]
)

=== hktest_code_g
// TODO hktest_todo_a
hktest_code_todo /* todo hktest_todo_b */ hktest_code_todo2
