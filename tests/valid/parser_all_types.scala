import ifj26.*
def types(a: Int, b: Double, c: String, d: Unit): Unit =
  val x: Int = 0
  var y: Double = 1.25e2
  val z: String = "hello\nworld"
  print(x)
  print(y)
  print(z)
@main def typeMain(): Unit =
  types(0, 0.5, "s", "")
