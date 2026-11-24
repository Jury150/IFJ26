import ifj26.*

def identity(value: Int): Int = value
def add(left: Int, right: Int): Int = left + right
def choose(value: Int): Int =
  if value > 0 then
    return value
  else
    return 0

@main def main(): Unit =
  val a = add(identity(1 + 2), (3 * 4) - identity(5))
  val b = identity(add(identity(a), add(6, 7)))
  val c = choose(-identity((b + 1) * 2))
  print(a + b + c)
