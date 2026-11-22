import ifj26.*

def subtract(a: Int, b: Int): Int = a - b

def asDouble(n: Int): Double = n

def announce(text: String): Unit =
  print(text)
  print("\n")

def factorial(n: Int): Int =
  if n <= 1 then
    return 1
  else
    val previous = n - 1
    val smaller = factorial(previous)
    return n * smaller

@main def main(): Unit =
  val difference = subtract(9, 4)
  val result = factorial(5)
  val converted = asDouble(3)
  val integer = toInt(converted)
  print(difference)
  print("\n")
  print(result)
  print("\n")
  print(integer)
  print("\n")
  announce("hotovo")