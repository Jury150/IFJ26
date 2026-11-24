import ifj26.*

def lengthAfterConversion(value: Double): Int = strLength(toStr(value))

@main def main(): Unit =
  val a = strLength(subStr("abcdef", 1 + 1, 2 * 2))
  val b = toInt(1.0 + 2.0)
  val c = lengthAfterConversion(toDouble(a + b))
  val d = ord(chr(65 + 1), 0)
  print(a + b + c + d)
