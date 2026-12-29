/* hktest_comment header
 * hktest_comment_cont hktest_indent */
type hktest_item_props = {
  hktest_body_props: string
}

const hktest_func_hil_arrow = <T,>(a: T): T => {
  const hktest_body_arrow = a;
  return hktest_body_arrow;
};

function hktest_func_hil_app(props: hktest_item_props) {
  const hktest_body_app = "hktest_string_a"; // hktest_comment one
  return (
    <div className="hktest_string_b">
      <p>{hktest_code_call_arrow(props)}</p>
      {[1, 2].map((a) => (
        <b key={a} />
      ))}
    </div>
  );
}

hktest_code_call_app(null);
