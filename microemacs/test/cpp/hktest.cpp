// hktest_comment header
// hktest_comment_cont hktest_indent
#include <string>
#include <vector>

#define hktest_item_define 1
#define hktest_item_define2 1 // hktest_comment /* define

namespace hktest_code_ns {
int hktest_code_z = 0;
}

namespace a hktest_code_macro(x) {
}

name_t hktest_func_name(int a);
namespace_t hktest_func_names(int a);

class hktest_item_class
{
public:
    explicit hktest_item_class(int hktest_code_arg);
    virtual ~hktest_item_class();
    int method(int a) const;
private:
    int hktest_code_member;
};

struct hktest_item_struct
{
    int hktest_code_field;
};

int hktest_code_a; /* hktest_comment one */ int hktest_code_b;
/* hktest_comment two
 * hktest_comment_cont three */
int hktest_code_c; // hktest_comment four
const char *hktest_code_d = "/* hktest_string_a"; int hktest_code_e;
const char *hktest_code_f = "// hktest_string_b \" hktest_string_c"; int hktest_code_g;
char hktest_code_h = '"'; int hktest_code_i;
const char *hktest_code_j = R"(hktest_string_d)"; int hktest_code_k;

hktest_item_class::hktest_item_class(int hktest_code_arg) : hktest_code_member(hktest_code_arg)
{
    int hktest_body_ctor = 1;
    hktest_code_member += hktest_body_ctor;
}

hktest_item_class::~hktest_item_class()
{
    int hktest_body_dtor = 0;
    hktest_code_ns::hktest_code_z = hktest_body_dtor;
}

int hktest_item_class::method(int a) const
{
    int hktest_body_method = a;
    if(a > 1)
    {
        a++;
    }
    else
        a--;
    return hktest_body_method + hktest_code_member;
}

template <typename T>
T hktest_func_hil_template(T a)
{
    T hktest_body_template = a;
    return hktest_body_template;
}

static std::vector<int>
hktest_func_hil_vector(const std::string &a)
{
    std::vector<int> hktest_body_vector;
    for(char c : a)
    {
        switch(c)
        {
        case 'a':
            hktest_body_vector.push_back(1);
            break;
        default:
            break;
        }
    }
    return hktest_body_vector;
}

int main(int argc, char *argv[])
{
    hktest_item_class a(argc);
    return a.method(hktest_code_call_template(1)) + (int) hktest_code_call_vector("a").size();
}

int hktest_func_hil_digit(int a)
{
    int hktest_body_digit = 1'000;
    if(a > 0xff'ff)
        a = 2;
    a = max(1'000'000,
            '(', u8'"', '\'');
    return a;
}

enum hktest_item_enum { hktest_code_red, hktest_code_blue };

enum class hktest_item_enumc : unsigned
{
    hktest_code_green
};

const char *hktest_code_raw = R"sql(hktest_string_e "a" from b)sql"; // hktest_comment six
const char *hktest_code_raw2 = R"(hktest_string_f /*
  hktest_string_g )x" // {
# hktest_string_h
)"; int hktest_code_l;

[[nodiscard]] constexpr int hktest_func_hil_attr(int a) noexcept
{
    int hktest_body_attr = a;
    if constexpr (sizeof(a) > 2)
        return 0;
    return hktest_body_attr;
}

class hktest_item_split
{
    int hktest_code_split(int a,
                          int b) const {
        int hktest_code_split2 = a;
        /* brackets (which [don't match) are
         * ignored in a comment */
        return hktest_code_split2;
    }
    void hktest_code_lambda() {
        std::for_each(a.begin(), a.end(), [&](int x) {
            hktest_code_lambda2(x);
        });
    }
};

int hktest_func_proto(int a);
class hktest_item_inline
{
    int hktest_code_key_get() const { return hktest_code_call_b(1); }
    explicit hktest_code_key_ctor(int a) : b(a), c(1) {
        int hktest_code_x = hktest_code_call_c(a)
              + hktest_code_call_d(a);
        if (a &&
            hktest_code_call_e(a)) {
            HKTEST_FOREACH(a) {
            }
        }
    }
};
std::string hktest_func_hil_qualified(int a, std::string b)
{
    std::string hktest_body_qualified = hktest_code_call_f(a);
    return hktest_body_qualified;
}
