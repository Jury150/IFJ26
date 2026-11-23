import ifj26.*

def increment(n: Int): Int = n + 1

def ignore(n: Int): Unit =
  val result = n + 100
  result

@main def main(): Unit =
  var i = 0
  var total = 0
  while i < 2000 do
    val next = increment(i)
    total = total + next
    increment(i)
    ignore(i)
    val character = chr(65)
    val text = "x" + character
    val size = strLength(text)
    total = total + size
    i = i + 1
  print(total)
  print(",")
  print(i)
  print("\n")
