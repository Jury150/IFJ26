import ifj26.*

def gcd(a: Int, b: Int): Int =
  if b == 0 then
    return a
  else
    val quotient = a / b
    val remainder = a - quotient * b
    return gcd(b, remainder)

@main def main(): Unit =
  val first = gcd(1071, 462)
  val second = gcd(0, 12)
  val third = gcd(37, 19)
  print(first)
  print(",")
  print(second)
  print(",")
  print(third)
  print("\n")
