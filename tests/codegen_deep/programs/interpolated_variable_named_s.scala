import ifj26.*

def s(x: Int): Int = x + 1

@main def main(): Unit =
  val value = s(1)
  print(value)
  print("|")
  print(s"$value")
  print("|")
  print(s (2))
  print("\n")
