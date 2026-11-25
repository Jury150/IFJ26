import ifj26.*

def mark(label: String, value: Boolean): Boolean =
  print(label)
  value

@main def main(): Unit =
  val a = false && mark("A", true)
  val b = true || mark("B", false)
  val c = true && mark("C", false)
  val d = false || mark("D", true)
  val e = mark("E", false) && mark("F", true)
  val g = mark("G", true) || mark("H", true)
  val h = mark("I", true) && mark("J", true) || mark("K", true)
  print("|")
  print(s"$a,$b,$c,$d,$e,$g,$h")
  print("|")
  var i = 0
  while i < 3 && mark("W", true) do
    i = i + 1
  print("|")
  print(i)
  print("\n")
