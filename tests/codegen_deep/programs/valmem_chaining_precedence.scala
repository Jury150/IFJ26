import ifj26.*

def base(): Double = 1.25

def scale(value: Double): Double = value * 2.0

def label(value: String): String = "[" + value + "]"

@main def main(): Unit =
  val groupedFloor = (base() + 1.5).floor.toInt
  val mixed = 3 + 2.9.floor.toInt * 4
  val stringLength = ("ab" + "cd").length
  val callFloor = scale(base()).floor.toString
  val chainedLength = callFloor.length.toString
  val nestedArgument = label(scale(base()).floor.toString)
  print(groupedFloor)
  print("|")
  print(mixed)
  print("|")
  print(stringLength)
  print("|")
  print(callFloor)
  print("|")
  print(chainedLength)
  print("|")
  print(nestedArgument)
  print("\n")
