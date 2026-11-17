import ifj26.*
def f(x: Int): Int =
  val y = x
  if x > 0 then
    val y = x + 1
    y
  else
    val y = 0
    y
  x
@main def app(): Unit =
  val result = f(2)
  print(result)
