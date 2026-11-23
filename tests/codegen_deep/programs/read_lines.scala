import ifj26.*

def describe(text: String): Unit =
  val length = strLength(text)
  val last = length - 1
  val firstCode = ord(text, 0)
  val lastCode = ord(text, last)
  print(length)
  print(",")
  print(firstCode)
  print(",")
  print(lastCode)
  print("\n")

@main def main(): Unit =
  val first = readLine()
  val second = readLine()
  val third = readLine()
  describe(first)
  describe(second)
  describe(third)
