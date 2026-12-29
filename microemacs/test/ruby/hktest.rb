#!/usr/bin/env ruby
# hktest_comment header
# hktest_comment_cont hktest_indent
hktest_code_a = 1 # hktest_comment one
hktest_code_b = "# hktest_string_a"; hktest_code_c = 1
hktest_code_d = '# hktest_string_b \' hktest_string_c'; hktest_code_e = 1
hktest_code_f = "#{1} hktest_string_d"; hktest_code_g = 1
hktest_code_h = %q(hktest_string_e it's); hktest_code_i = 1
hktest_code_j = hktest_code_b =~ /["#]/; hktest_code_k = 1

=begin
hktest_comment two don't
=end
hktest_code_l = 1

module HkOuter
  class HkInner < Object
    attr_reader :hktest_body_module

    def initialize(a)
      @hktest_code_m = a
    end

    def self.hktest_func_hil_self(a)
      a
    end
  end
end

class HkTop
  def hktest_func_hil_method?
    @hktest_body_class
  end
end

def hktest_func_hil_one(a, b = 1)
  hktest_body_one = a
  if a > 1
    a += 1
  elsif a == 1
    a = 2
  else
    a -= 1
  end
  [1, 2].each do |x|
    puts x
  end
  a = 0 if a < 0
  case a
  when 1
    a = 2
  end
  hktest_body_one + a
end

def hktest_func_hil_two
  hktest_body_two = 1
  while hktest_body_two < 10
    hktest_body_two += 1
  end
  begin
    hktest_code_call_one(1)
  rescue StandardError
    puts 'hktest_string_f'
  end
end

hktest_code_call_two
hktest_code_call_a(1)
