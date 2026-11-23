import ifj26.*

def combine(a: Int, text: String, fraction: Double, b: Int, suffix: String): Int =
  print(text)
  print(suffix)
  val truncated = toInt(fraction)
  val result = a * 100 + b * 10 + truncated
  result

def answer(): Int = 42

def widen(value: Double): Double = value / 2.0

@main def main(): Unit =
  val result = combine(2, "L", 3.75, 4, "R")
  val constant = answer()
  val widened = widen(7)
  val text = toStr(widened)
  print(":")
  print(result)
  print(",")
  print(constant)
  print(",")
  print(text)
  print("\n")
