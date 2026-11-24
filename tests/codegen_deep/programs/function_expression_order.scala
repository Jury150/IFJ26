import ifj26.*

def mark(label: String, value: Int): Int =
  print(label)
  value

def combine(a: Int, b: Int, c: Int): Int = a * 100 + b * 10 + c
def increment(value: Int): Int = value + 1

@main def main(): Unit =
  val result = increment(combine(mark("A", 1 + 1), mark("B", 2 * 2), mark("C", (3 + 1) / 2)))
  print(":")
  print(result)
  print("\n")
