/* hktest_comment header
 * hktest_comment_cont hktest_indent */
package hktest

import scala.collection.mutable

trait hktest_item_trait {
  val hktest_body_trait: Int
}

sealed abstract class hktest_item_abstract(val a: Int) {
  val hktest_body_abstract = 1
}

case class hktest_item_case(hktest_code_a: Int)

object hktest_item_object {
  val hktest_code_b = 1 /* hktest_comment one */; val hktest_code_c = 1
  val hktest_code_d = 1 // hktest_comment two
  val hktest_code_e = "/* hktest_string_a"; val hktest_code_f = 1
  val hktest_code_g = "// hktest_string_b \" hktest_string_c"; val hktest_code_h = 1
  val hktest_code_i = """hktest_string_d "quoted"
  // hktest_string_e \"""; val hktest_code_j = 1
  val hktest_code_k = '"'; val hktest_code_l = 1
  val hktest_code_m = s"hktest_string_f ${1}"; val hktest_code_n = 1
  val hktest_body_object = 1

  def hktest_func_one(a: Int, b: Seq[String]): Int = {
    var c = a
    if (a > 1) {
      c += 1
    } else {
      c -= 1
    }
    b.foreach { s =>
      c += s.length
    }
    a match {
      case 1 => c
      case _ => 2
    }
  }

  private def hktest_func_private(a: Int): Int = a + 1

  override def hktest_func_noargs: String = "a"

  def hktest_func_generic[T](a: T): T = a
}

case object hktest_item_caseobject {
  val hktest_body_caseobject = 1
}
