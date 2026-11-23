import ifj26.*

def makeUnit(): Unit =
  ()

@main def main(): Unit =
  val negative = -42
  val integerText = toStr(negative)
  val doubleText = toStr(12.5)
  val stringText = toStr("abc")
  val unit = makeUnit()
  val unitText = toStr(unit)
  val message = "value=" + doubleText
  print(integerText)
  print("\n")
  print(message)
  print("\n")
  print(stringText)
  print("\n")
  print(unitText)
  print("\n")