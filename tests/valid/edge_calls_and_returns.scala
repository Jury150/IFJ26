import ifj26.*

def identity(value: String): String = value

def nestedCalls(value: String): String = identity(value)

def earlyReturn(value: Int): Int =
  if value == 0 then
    return 0
  else
    return value

def unitBody(): Unit =
  print("unit")
  ()

@main def callEdges(): Unit =
  val text = nestedCalls("edge")
  val number = earlyReturn(0)
  unitBody()
  print(text)
