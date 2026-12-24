; hktest_comment header
; hktest_comment_cont

[hktest_item_setup]
AppName=hktest_body_setup
; hktest_comment one
DefaultDirName={pf}\hktest_code_a

[hktest_item_files]
Source: "hktest_string_a"; DestDir: hktest_body_files; Flags: hktest_code_b
Source: "a ; hktest_string_b"; DestDir: hktest_code_c
