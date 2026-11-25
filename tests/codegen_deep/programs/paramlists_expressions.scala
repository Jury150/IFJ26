import ifj26.*

def base: Int = 10
def label: String = "n="
def scale(factor: Double)(value: Int): Double = factor * value
def mix(a: Int, b: Int)()(c: String): String =
  val total = a + b
  return c + toStr(total)

@main def main(): Unit =
  print(base * 2 + base)
  print("|")
  print(label + toStr(base))
  print("|")
  print(toStr(scale(1.5)(base)))
  print("|")
  print(mix(base, 2)()(label))
  print("|")
  print(base.toString)
  print("|")
  print(add3(1)(2)(base))
  print("\n")

def add3(a: Int)(b: Int)(c: Int): Int = a + b + c
