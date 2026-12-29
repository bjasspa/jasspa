#!/usr/bin/env python3
# hktest_comment header
# hktest_comment_cont hktest_indent
import os

hktest_code_a = 1  # hktest_comment one
hktest_code_b = "# hktest_string_a"; hktest_code_c = 1
hktest_code_d = '# hktest_string_b \' hktest_string_c'; hktest_code_e = 1
hktest_code_f = """hktest_string_d "quoted"
# hktest_string_e"""; hktest_code_g = 1
hktest_code_h = '''hktest_string_f don't
# hktest_string_g'''; hktest_code_i = 1
hktest_code_j = f"{os.sep} # hktest_string_h"; hktest_code_k = 1
hktest_code_n = max(
    [1_000, 0x1F],
    key=lambda x: x[0]
)
hktest_code_l = r'\d # hktest_string_i'; hktest_code_m = 1


class hktest_item_class(object):
    """hktest_string_j"""

    def __init__(self, a):
        self.hktest_body_class = a

    @property
    def hktest_func_hil_method(self):
        return self.hktest_body_class

    async def hktest_func_hil_async_method(self):
        return 1


class hktest_item_plain:
    hktest_body_plain = 1


def hktest_func_hil_one(a, b=1):
    hktest_body_one = a
    if a > 1:
        a += 1
    else:
        a -= 1
    match a:
        case 1:
            a = (b,
                 a)
        case _:
            a = max(
                b,
                a
            )
    return hktest_body_one + a


@staticmethod
def hktest_func_hil_decorated(a):
    hktest_body_decorated = a
    return hktest_body_decorated


async def hktest_func_hil_async(a):
    hktest_body_async = a
    return hktest_body_async


if __name__ == "__main__":
    print(hktest_code_call_one(1), os.getcwd())
    hktest_code_call_a(1)
    hktest_code_num_a = 12
