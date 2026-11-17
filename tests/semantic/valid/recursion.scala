import ifj26.*
def recur(x: Int): Int = recur(x)
@main def app(): Unit =
  val value = recur(5)
  print(value)
