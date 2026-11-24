import ifj26.*

def twice(value: Int): Int = value * 2
def combine(left: Int, right: Int): Int = left + right
def asDouble(value: Double): Double = value

@main def main(): Unit =
  val result = combine(twice(2 + 3), combine(4, twice(1)))
  val widened = asDouble(combine(1, 2))
  val textLength = strLength(toStr(widened))
  print(result + textLength)
