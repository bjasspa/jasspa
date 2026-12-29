<?php
/* hktest_comment header
 * hktest_comment_cont hktest_indent */
$hktest_code_a = 1; /* hktest_comment one */ $hktest_code_b = 1;
$hktest_code_c = 1; // hktest_comment two
$hktest_code_d = 1; # hktest_comment three
$hktest_code_e = "/* hktest_string_a"; $hktest_code_f = 1;
$hktest_code_g = '// hktest_string_b \' hktest_string_c'; $hktest_code_h = 1;
$hktest_code_i = "# hktest_string_d"; $hktest_code_j = 1;

function hktest_func_hil_one($a)
{
  $hktest_body_one = $a;
  if($a > 1)
  {
    $a++;
  }
  return $hktest_body_one + $a;
}

function hktest_func_hil_two10($a) {
  $hktest_body_two = $a;
  foreach($a as $b) {
    $hktest_body_two .= $b;
  }
  return $hktest_body_two;
}

class hktest_item_class
{
  private $hktest_code_member;
  public function hktest_func_hil_public($a)
  {
    $a = function ($b) { return hktest_code_call_a($b); };
    return $this->hktest_code_member;
  }
  protected static function hktest_func_hil_static($a)
  {
    return $a;
  }
}
?>
<html>
<!-- hktest_comment four
-- hktest_comment_cont -->
<body class="hktest_string_e">
  <h1>hktest_item_head</h1>
  <p>hktest_code_k <?php echo $hktest_code_a; /* hktest_comment five */ ?> hktest_code_l</p>
</body>
</html>
