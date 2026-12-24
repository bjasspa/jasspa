/* hktest_comment header
 * hktest_comment_cont
 */
%{
#include <stdio.h>
int yylex(void);
void yyerror(const char *s);
int hktest_code_a = 1; // hktest_comment one
const char *hktest_code_b = "/* hktest_string_a"; int hktest_code_c = '"'; /* hktest_comment two */
int hktest_code_d = '\'';
%}
%token NUMBER /* hktest_comment three */
%left '+' '-'
%start input
%%
hktest_item_expr: /* hktest_comment four */
      NUMBER
    | hktest_item_expr '+' hktest_item_expr { $$ = $1 + $3; }
    ;

hktest_item_line : hktest_item_expr '\n' { printf("hktest_string_b %d\n", $1); }
    ;

hktest_item_list
    : hktest_item_line
    | hktest_item_list hktest_item_line
    ;

input: hktest_item_list ;
%%
int hktest_func_one(int a)
{
    int hktest_code_e = a;
    if(a > 1)
        return hktest_code_e;
    return 0;
}
/* hktest_comment five */
