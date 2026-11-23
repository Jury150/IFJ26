import ifj26.*

def fibonacci(n: Int): Int =
  if n <= 1 then
    return n
  else
    val leftIndex = n - 1
    val left = fibonacci(leftIndex)
    val rightIndex = n - 2
    val right = fibonacci(rightIndex)
    return left + right

def sum(n: Int): Int =
  if n == 0 then
    return 0
  else
    val saved = n
    val previous = n - 1
    val rest = sum(previous)
    return saved + rest

@main def main(): Unit =
  val saved = 999
  val fib = fibonacci(12)
  val total = sum(100)
  print(fib)
  print(",")
  print(total)
  print(",")
  print(saved)
  print("\n")
