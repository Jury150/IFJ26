import ifj26.*

def expressionMatrix(a: Int, b: Int, c: Int): Int =
  val p = (a + b) * (c - a)
  val q = a + b * c - a / 2
  val r = ---a + -(b - c)
  val s = a == b
  val t = a != b
  val u = a < b
  val v = a + (b * (c + (a - (b / (c + 1)))))
  return p + q + r + s + t + u + v

@main def edgeExpressions(): Unit =
  val result = expressionMatrix(0, 1, 2)
  print(result)
