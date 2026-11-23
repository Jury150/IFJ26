import ifj26.*

@main def main(): Unit =
  val middle = subStr("ABCDE", 1, 4)
  val empty = subStr("ABCDE", 2, 2)
  val whole = subStr("ABCDE", 0, 5)
  print(middle)
  print("|")
  print(empty)
  print("|")
  print(whole)
  print("\n")