import ifj26.*
def f(x: Int): Int =
  x = 2
  x
@main def app(): Unit =
  val x = f(1)
  print(x)
