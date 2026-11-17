import ifj26.*
def f(x: Int): Int =
  if x > 0 then
    return x
  else
    print(x)
@main def app(): Unit =
  val x = f(1)
  print(x)
