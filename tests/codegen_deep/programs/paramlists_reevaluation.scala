import ifj26.*

def next: Int = readInt()

def countdown(n: Int)(step: Int): Int =
  if n <= 0 then
    return 0
  else
    return n + countdown(n - step)(step)

@main def main(): Unit =
  val first = next
  val second = next
  print(first)
  print(",")
  print(second)
  print(",")
  print(countdown(10)(3))
  print("\n")
