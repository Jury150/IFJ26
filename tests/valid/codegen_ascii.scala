import ifj26.*

@main def main(): Unit =
  val negative = -1
  val empty = ord("", 0)
  val outside = ord("ABC", 3)
  val before = ord("ABC", negative)
  val character = chr(127)
  val code = ord(character, 0)
  val zero = chr(0)
  val length = strLength(zero)
  print(empty)
  print("\n")
  print(outside)
  print("\n")
  print(before)
  print("\n")
  print(code)
  print("\n")
  print(length)
  print("\n")