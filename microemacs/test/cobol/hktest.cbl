      * hktest_comment header
       IDENTIFICATION DIVISION.
       PROGRAM-ID. HKTEST.
       DATA DIVISION.
       WORKING-STORAGE SECTION.
       01  hktest_code_a      PIC 9(4) VALUE 1.
       01  hktest_code_b      PIC X(40) VALUE "* hktest_string_a".
       01  hktest_code_c      PIC X(40) VALUE '*> hktest_string_b'.
      * hktest_comment three don't
       01  hktest_code_d      PIC 9(4) VALUE 2.
       PROCEDURE DIVISION.
       hktest_item_other SECTION.
           ADD 1 TO hktest_code_a. *> hktest_comment five
           ADD 1 TO hktest_code_d.
       hktest_item_main SECTION.
           COMPUTE hktest_code_a = hktest_code_a * hktest_code_d.
           DISPLAY "hktest_string_c" hktest_code_a.
           PERFORM hktest_item_other.
           STOP RUN.
      * hktest_comment four
       hktest_item_para.
           DISPLAY hktest_code_d.
