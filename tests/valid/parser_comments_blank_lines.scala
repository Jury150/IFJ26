// leading comment
import ifj26.*

/* block comment */
def identity(x: String): String = // trailing comment
  // inside body
  val y = x

  y
@main def comments(): Unit =
  val result = identity("ok")
  print(result) // end
