import ifj26.*

@main def main(): Unit =
  val text = "ABC"
  val first = ord(text, 0)
  val second = ord(text, 1)
  val letter = chr(second)
  val joined = "letter=" + letter
  val message = joined + "!"
  print(first)
  print("\n")
  print(message)
  print("\n")