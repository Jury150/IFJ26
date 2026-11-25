import ifj26.*

def value: Int = 1

def sideEffect: Unit =
  print("S")

@main def main(): Unit =
  print(value)
  sideEffect
  val value = 7
  print(value)
  print("\n")
