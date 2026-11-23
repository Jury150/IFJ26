import ifj26.*

def isEven(n: Int): Int =
  if n == 0 then
    return 1
  else
    val previous = n - 1
    val answer = isOdd(previous)
    return answer

def isOdd(n: Int): Int =
  if n == 0 then
    return 0
  else
    val previous = n - 1
    val answer = isEven(previous)
    return answer

@main def main(): Unit =
  val even = isEven(100)
  val odd = isOdd(101)
  val other = isEven(101)
  print(even)
  print(",")
  print(odd)
  print(",")
  print(other)
  print("\n")
