import ifj26.*

@main def main(): Unit =
  val text = readLine()
  val start = readInt()
  val end = readInt()
  val result = subStr(text, start, end)
  print("[")
  print(result)
  print("]\n")
