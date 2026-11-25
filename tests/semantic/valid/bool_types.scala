import ifj26.*
def flip(v: Boolean): Boolean = !v
def inferred(a: Int): Boolean = a > 0 && a < 10
def unitEnd(v: Boolean): Unit =
  if v then
    print("v")
def unitEnd2(v: Boolean): Unit =
  if v then
    print("w")
@main def app(): Unit =
  var b: Boolean = flip(inferred(5))
  b = b || readBoolean()
  unitEnd(b)
  unitEnd2(!b)
  val same = b == inferred(20)
  print(same != true)
