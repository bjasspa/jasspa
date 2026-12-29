/* hktest_comment header
 * hktest_comment_cont */
CREATE TABLE hktest_item_a (
  hktest_code_b INTEGER PRIMARY KEY, -- hktest_comment one
  hktest_body_a INTEGER,
  hktest_code_c VARCHAR(10) /* hktest_comment two */ DEFAULT 'a', hktest_code_d INTEGER
);
INSERT INTO hktest_item_a VALUES (1, '-- hktest_string_a', 2); SELECT hktest_code_b FROM hktest_item_a;
INSERT INTO hktest_item_a VALUES (2, 'it''s hktest_string_b', 3); SELECT hktest_code_c FROM hktest_item_a;
INSERT INTO hktest_item_a VALUES (3, 'C:\hktest_string_c\', 4); SELECT hktest_code_d FROM hktest_item_a;
SELECT hktest_code_b AS remark, hktest_code_d FROM hktest_item_a;
CREATE TABLE IF NOT EXISTS hktest_item_table (
  hktest_body_table INTEGER -- hktest_comment three
);
CREATE OR REPLACE VIEW hktest_item_view AS SELECT 1.5e3;
CREATE UNIQUE INDEX hktest_item_index ON hktest_item_table (hktest_code_e);
create procedure hktest_func_hil_proc()
begin
  if a > 0x1F then
    select hktest_body_proc;
  end if;
end;
CREATE DEFINER='root'@'localhost' FUNCTION hktest_func_hil_func(a INT) RETURNS INT
BEGIN
  RETURN hktest_body_func;
END;
CREATE TRIGGER hktest_item_trigger AFTER INSERT ON hktest_item_table
BEGIN
  SET hktest_body_trigger = 1;
END;
CREATE OR REPLACE FUNCTION IF NOT EXISTS hktest_func_hil_replace (a INT) RETURNS INT
BEGIN
  RETURN hktest_code_call_a(1);
END;
DROP FUNCTION hktest_code_call_b;
ALTER PROCEDURE hktest_func_hil_alter
AS
BEGIN
  EXECUTE FUNCTION hktest_code_call_c(1);
END;
