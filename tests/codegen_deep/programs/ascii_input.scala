import ifj26.*

@main def main(): Unit =
  val number = readInt()
  val character = chr(number)
  val code = ord(character, 0)
  print(code)
  print("\n")
