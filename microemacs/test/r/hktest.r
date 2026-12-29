#!/usr/bin/env Rscript
# hktest_comment header
# hktest_comment_cont hktest_indent
hktest_code_a <- 1 # hktest_comment one
hktest_code_b <- "# hktest_string_a"; hktest_code_c <- 1
hktest_code_d <- '# hktest_string_b \' hktest_string_c'; hktest_code_e <- 1
hktest_code_f <- r"(hktest_string_d "quoted" \)"; hktest_code_g <- 1
hktest_code_h <- c("a","b");# hktest_comment two
hktest_code_i <- 1

hktest_func_one <- function(a, b = 1) {
    hktest_body_one <- a
    if (a > 1) {
        a <- a + 1
    } else {
        a <- a - 1
    }
    for (i in 1:10) {
        print(i)
    }
    return(hktest_body_one + a)
}

# hktest_comment three, functions assigned with = are not listed
hktest_code_j = function(a) {
    return(a)
}
# hktest_comment four

hktest_func_tight<-function(a)
{
    hktest_body_tight <- a
}

print(hktest_func_one(1))
hktest_code_num_a <- 1.5
