import ifj26.*
def caller(x: Int): Int = later(x)
@main def app(): Unit =
  val value = caller(3)
  print(value)
def later(x: Int): Int = x + 1
