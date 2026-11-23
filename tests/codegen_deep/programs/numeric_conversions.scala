import ifj26.*

def implicitResult(value: Int): Double =
  val result = value + 1
  result

def explicitResult(value: Int): Double =
  return value

@main def main(): Unit =
  val negative = -7
  val quotient = negative / 2
  val mixed = 7 / 2.0
  val widened = implicitResult(4)
  val returned = explicitResult(6)
  var assigned: Double = 1
  assigned = 3
  val expression = (2 + 3) * 4 - 18 / 3
  val mixedText = toStr(mixed)
  val widenedText = toStr(widened)
  val returnedText = toStr(returned)
  val assignedText = toStr(assigned)
  print(quotient)
  print(",")
  print(mixedText)
  print(",")
  print(widenedText)
  print(",")
  print(returnedText)
  print(",")
  print(assignedText)
  print(",")
  print(expression)
  print("\n")
