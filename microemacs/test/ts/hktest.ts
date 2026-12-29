/* hktest_comment header
 * hktest_comment_cont hktest_indent */
let hktest_code_a = 1; /* hktest_comment one */ let hktest_code_b = 2;
/* hktest_comment two
 * hktest_comment_cont three */
let hktest_code_c = 3;
// hktest_comment four
let hktest_code_d = 4; // hktest_comment five
let hktest_code_e = "/* hktest_string_a"; let hktest_code_f = 5;
let hktest_code_g = '// hktest_string_b'; let hktest_code_h = 6;

const hktest_code_i = `hktest_string_d // it's`; let hktest_code_x = 7;
const hktest_code_j = `hktest_string_e
   "hktest_string_f ${hktest_code_i + 'hktest_string_g'} hktest_string_h
{ hktest_string_i`; // hktest_comment six
const hktest_code_k = hktest_code_j.replace(/[/'"`({]/g, ''); // hktest_comment seven
const hktest_code_l2 = a.split(/[\]`/]/); const hktest_code_l3 = /[\]/`]/g; // hktest_comment regex
const hktest_code_l4 = a.match(/[^\d\]/'"]/g) || /\[/; const hktest_code_l5 = /[\w/`]+/; const hktest_code_l6 = /ab[/]c/; const hktest_code_l7 = /[\w\d\]/`]/;
const hktest_code_l = hktest_code_c / 2; // hktest_comment eight /

enum hktest_item_enum {
  hktest_body_enum,
  Other
}

interface hktest_item_interface {
  hktest_body_interface: number;
}

function hktest_func_hil_one(a: number): number {
  let hktest_body_one = a;
  if (a > 1) {
    hktest_body_one++;
  }
  return hktest_body_one;
}

function hktest_func_hil_two(): void {
  let hktest_body_two = hktest_code_a + hktest_code_b + hktest_code_c;
  console.log(hktest_code_e, hktest_code_g, hktest_body_two);
}

export type hktest_item_type<T> = {
  hktest_body_type: Array<T>
  b?: string
}

type hktest_item_union =
  | 'a'
  | 'b';

export async function hktest_func_hil_three<T>(a: Promise<T>): Promise<T> {
  const hktest_body_three = await a;
  return hktest_body_three;
}

export const hktest_func_hil_four = async (a: number): Promise<void> => {
  const hktest_body_four = <number>a;
};

export abstract class hktest_item_class<T> extends hktest_code_t implements hktest_code_u {
  private readonly hktest_body_class: T;
  constructor(
    public a: number
  ) {
    super();
  }
  protected async hktest_item_method<U>(a: U): Promise<void> {
    if (a) {
      await a!;
    }
  }
}

hktest_code_m.then((a) => {
  if (a)
    hktest_code_n(a, {
      a: 1,
      b: 2
    });
  else
    return;
}).catch((e) => {
  switch (e) {
  case 1:
    hktest_code_o = e
    hktest_code_p()
    break;
  default:
    hktest_code_q(e)
      .then(hktest_code_r)
      .then(hktest_code_s);
  }
});

hktest_code_call_two();
hktest_code_call_one(hktest_code_d + hktest_code_f + hktest_code_h);

class hktest_item_methods {
  private hktest_func_hil_method(a: number, b = c(1)): number {
    const hktest_code_method = a;
    if(hktest_code_call_a(a)) {
      return hktest_code_call_b(a);
    }
  }
  static hktest_func_hil_static<T>(a: T) {
    const hktest_code_static = a ? hktest_code_call_d(a) : { b: 1 };
    return hktest_code_static;
  }
}
const hktest_code_call_c = (1 + 2) * 3;
