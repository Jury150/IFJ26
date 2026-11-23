import ifj26.*

@main def main(): Unit =
  val zero = chr(0)
  val text = "A" + zero + "B"
  val length = strLength(text)
  val middle = subStr(text, 1, 2)
  val code = ord(middle, 0)
  val middleLength = strLength(middle)
  print(length)
  print(",")
  print(code)
  print(",")
  print(middleLength)
  print(":")
  print(text)
  print("\n")
