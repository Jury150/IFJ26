import ifj26.*

@main def main(): Unit =
  val length = strLength("ABC")
  val empty = strLength("")
  val positive = toInt(12.9)
  val negative = -12.9
  val truncated = toInt(negative)
  val promoted = toInt(7)
  print(length)
  print("\n")
  print(empty)
  print("\n")
  print(positive)
  print("\n")
  print(truncated)
  print("\n")
  print(promoted)
  print("\n")
  strLength("unused")
  toInt(1.5)