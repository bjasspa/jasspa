/* hktest_comment header
 * hktest_comment_cont */
CREATE TABLE hktest_code_a (
  hktest_code_b INTEGER PRIMARY KEY, -- hktest_comment one
  hktest_code_c VARCHAR(10) /* hktest_comment two */ DEFAULT 'a', hktest_code_d INTEGER
);
INSERT INTO hktest_code_a VALUES (1, '-- hktest_string_a', 2); SELECT hktest_code_b FROM hktest_code_a;
INSERT INTO hktest_code_a VALUES (2, 'it''s hktest_string_b', 3); SELECT hktest_code_c FROM hktest_code_a;
INSERT INTO hktest_code_a VALUES (3, 'C:\hktest_string_c\', 4); SELECT hktest_code_d FROM hktest_code_a;
SELECT hktest_code_b AS remark, hktest_code_d FROM hktest_code_a;
