import ifj26.*

def none: Int = 1
def empty(): Int = 2
def two(a: Int)(b: Int): Int = a + b
def emptyMiddle(a: Int)()(b: Int, c: Int): Int = a + b + c
def allEmpty()()(): Int = 3

@main def main(): Unit =
  val x = two(none)(empty())
  val y = emptyMiddle(x)()(1, 2)
  print(allEmpty()()() + y)
