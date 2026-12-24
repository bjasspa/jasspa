-- hktest_comment header
-- hktest_comment_cont
library ieee;
use ieee.std_logic_1164.all;

entity hktest_item_entity is
  port (
    hktest_code_a : in std_logic; -- hktest_comment one
    hktest_code_b : out std_logic_vector(7 downto 0)
  );
end entity hktest_item_entity;

architecture hktest_item_rtl of hktest_item_entity is
  constant hktest_code_c : string := "-- hktest_string_a"; signal hktest_code_d : std_logic;
  constant hktest_code_e : string := "hktest_string_b "" -- hktest_string_c"; signal hktest_code_f : std_logic;
  constant hktest_code_g : string := "C:\hktest_string_d\"; signal hktest_code_h : std_logic;
  constant hktest_code_i : character := '"'; signal hktest_code_j : std_logic;

  function hktest_func_one(a : integer) return integer is
  begin
    return a + 1;
  end function;
begin
  hktest_item_process : process (hktest_code_a)
  begin
    if rising_edge(hktest_code_a) then
      hktest_code_d <= '1';
    end if;
  end process;
end architecture hktest_item_rtl;
