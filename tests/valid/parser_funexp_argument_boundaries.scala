import ifj26.*

def pack(a: Int, b: Int, c: Int, d: Int): Int = a * 1000 + b * 100 + c * 10 + d
def wrap(value: Int): Int = value

@main def main(): Unit =
  val result = pack(wrap(1), wrap((2 + 3) * 4), wrap(5 + 6), wrap(7))
  val empty = wrap(0)
  print(result)
