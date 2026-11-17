import ifj26.*
def widen(x: Int): Double = x
@main def app(): Unit =
  val a = 1
  val b: Double = a
  val c = widen(a)
  print(c)
