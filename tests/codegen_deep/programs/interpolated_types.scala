import ifj26.*

def unitValue(): Unit =
  print("")

@main def main(): Unit =
  val i = 42
  val d = 1.2345
  val text = "abc"
  val negative = 0 - 7
  print(s"i=$i|d=$d|t=$text|u=${unitValue()}|n=$negative|w=${2.0}|m=${i * d}")
  print("\n")
