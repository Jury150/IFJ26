import ifj26.*

def unitValue(): Unit =
  print("")

@main def main(): Unit =
  val text = "abc".toString
  val integer = 42.toString
  val decimal = 12.5.toString
  val unit = unitValue().toString
  val truncated = 12.9.toInt
  val textLength = "abc".length
  val emptyLength = "".length
  val negativeFloor = (-1.25).floor.toString
  val positiveFloor = 1.75.floor.toString
  print(text)
  print("|")
  print(integer)
  print("|")
  print(decimal)
  print("|")
  print(unit)
  print("|")
  print(truncated)
  print("|")
  print(textLength)
  print("|")
  print(emptyLength)
  print("|")
  print(negativeFloor)
  print("|")
  print(positiveFloor)
  print("\n")
