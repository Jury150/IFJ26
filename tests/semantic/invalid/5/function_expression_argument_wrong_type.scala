import ifj26.*

def needsInt(value: Int): Int = value

@main def main(): Unit =
  val result = needsInt(strLength("text") + 1.0)
