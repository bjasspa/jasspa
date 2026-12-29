/* hktest_comment header
 * hktest_comment_cont hktest_indent */
package hktest

import java.util.Date

val hktest_code_a = 1 /* hktest_comment one */; val hktest_code_b = 1
val hktest_code_c = 1 // hktest_comment two
val hktest_code_d = "/* hktest_string_a"; val hktest_code_e = 1
val hktest_code_f = "// hktest_string_b \" hktest_string_c"; val hktest_code_g = 1
val hktest_code_h = '"'; val hktest_code_i = 1
val hktest_code_j = """hktest_string_d "quoted"
// hktest_string_e \"""; val hktest_code_k = 1

interface hktest_item_interface {
    val hktest_body_interface: Int
}

data class hktest_item_data(val hktest_code_l: Int)

object hktest_item_object {
    val hktest_body_object = 1
}

enum class hktest_item_enum {
    hktest_body_enum
}

open class hktest_item_class(val a: Int) {
    val hktest_body_class = a

    override fun toString(): String {
        return "a"
    }

    private fun hktest_func_hil_private(a: Int = 1): Int {
        return a
    }
}

fun hktest_func_hil_one(a: Int, b: List<String>): Int {
    var hktest_body_one = a
    if (a > 1) {
        hktest_body_one++
    } else {
        hktest_body_one--
    }
    when (a) {
        1 -> println("1")
        else -> {
            println(b)
        }
    }
    return hktest_body_one
}

fun hktest_func_hil_short(a: Int) = a + 1

fun String.hktest_func_hil_extension(): Int {
    val hktest_body_extension = 1
    val hktest_code_num_a = 10L
    val hktest_code_num_b = 0..9
    return hktest_body_extension
}

suspend fun <T> hktest_func_hil_generic(a: T): T {
    val hktest_body_generic = a
    return hktest_body_generic
}

fun interface hktest_item_interface {
    fun hktest_func_hil_abstract(a: Int): Int
}
