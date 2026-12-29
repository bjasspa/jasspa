// hktest_comment header
module hktest_code_module (input clk, input a, output reg q);
  wire hktest_code_a; /* hktest_comment one */ wire hktest_code_b;
  /* hktest_comment two
   * hktest_comment_cont three */
  wire hktest_code_c;
  // hktest_comment four
  assign hktest_code_a = a; // hktest_comment five
  assign hktest_code_b = hktest_code_a;
  assign hktest_code_c = hktest_code_b;
  always @(posedge clk) begin
    q <= hktest_code_c;
    $display("// hktest_string_a"); $display("/* hktest_string_b", hktest_code_a);
  end
endmodule
