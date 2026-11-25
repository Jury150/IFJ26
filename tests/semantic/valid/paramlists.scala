import ifj26.*
def answer: Int = 42
def half(x: Double)(y: Int): Double = x / y
@main def app(): Unit =
  val a: Double = half(answer)(2)
  val b = later(a)()
  print(b)
def later(x: Double)(): Double = x + answer
