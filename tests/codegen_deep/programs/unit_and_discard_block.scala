import ifj26.*

def finish(text: String): Unit =
  return print(text)
  print("BAD_AFTER_RETURN")

def discard(n: Int): Unit =
  val next = n + 1
  next

def makeUnit(): Unit =
  ()

@main def main(): Unit =
  val first = print("A")
  val second = makeUnit()
  if first == second then
    print("=")
  else
    print("BAD_EQUALITY")
  val discarded = discard(7)
  print(discarded)
  print(":")
  finish("B")
  print("C\n")
