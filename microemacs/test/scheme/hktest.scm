; hktest_comment header
(hktest_code_0)
#| hktest_comment one
hktest_comment_cont |#
(define hktest_item_var "; hktest_string_a \" b") ; hktest_comment three don't
(define (hktest_func_one a b)
  (let ((hktest_code_a #\") (hktest_code_b 1)) ; hktest_comment four
    (if (> a 1)
        "hktest_string_b"
        'hktest_code_c)))
(define-syntax hktest_item_syntax
  (syntax-rules () ((_ a) (hktest_code_d a))))
(hktest_func_one 1 2)
