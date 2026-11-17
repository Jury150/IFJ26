import ifj26.*
def choose(x: Int): Int =
  if x == 0 then
    return 1
  else
    return x
@main def app(): Unit =
  val value = choose(2)
  print(value)
