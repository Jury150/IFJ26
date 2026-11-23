import ifj26.*

@main def main(): Unit =
  val text = " #\\\"\t\nend"
  val length = strLength(text)
  print(text)
  print("|")
  print(length)
  print("\n")
