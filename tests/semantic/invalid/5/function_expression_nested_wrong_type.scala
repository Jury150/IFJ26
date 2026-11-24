import ifj26.*

def needsText(value: String): String = value
def identity(value: Int): Int = value

@main def main(): Unit =
  val result = needsText(identity(3) + 1)
