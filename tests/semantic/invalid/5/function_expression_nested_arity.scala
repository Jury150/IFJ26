import ifj26.*

def one(value: Int): Int = value
def two(left: Int, right: Int): Int = left + right

@main def main(): Unit =
  val result = one(two(1))
