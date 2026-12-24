;;; hktest_comment header hktest_indent
(defvar hktest_item_var 1 "hktest_string_a ; b") ; hktest_comment one
(defconst hktest_item_const "hktest_string_b \" (")
(setq hktest_code_a ?\") ; hktest_comment two don't
(setq hktest_code_b 1)
(setq hktest_code_c 'hktest_code_d)

(defun hktest_func_one (a &optional b)
  "hktest_string_doc
  hktest_string_more"
  (interactive "p")
  ;; hktest_comment (three
  (if (> a 1)
    (progn
      (setq a 1)
      (setq b 2))
    (setq a 3))
  (+ a hktest_code_a))

(defmacro hktest_func_two (a)
  (list 'car a))
