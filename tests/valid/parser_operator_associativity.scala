import ifj26.*
def operators(a: Int, b: Int): Int =
  val x = a - b - 1
  val y = a / (b / 2)
  val z = (a + b) * (a - b)
  val q = a <= b
  val r = a >= b
  val s = a == b
  val t = a != b
  return x + y + z + q + r + s + t
@main def operatorMain(): Unit =
  val result = operators(3, 4)
  print(result)
