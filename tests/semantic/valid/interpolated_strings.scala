import ifj26.*
def label(n: Int): String = s"#$n"
@main def app(): Unit =
  val a: String = s"x${1 + 2.5}"
  val b = s"""$a
${label(3)}"""
  print(b + s"!")
