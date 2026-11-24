import ifj26.*

def mark(label: String, value: Int): Int =
  print(label)
  value

def combine(left: Int, right: Int): Int = left * 10 + right

def increment(value: Int): Int = value + 1

@main def main(): Unit =
  val nested = increment(combine(mark("A", 1) + 1, mark("B", 2) * 3))
  val builtin = strLength(subStr("abcd", 1, 3)) + toInt(2.0)
  print(",")
  print(nested)
  print(",")
  print(builtin)
  print("\n")
