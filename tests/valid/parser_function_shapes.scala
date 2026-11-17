import ifj26.*
def expressionBody(): Int = 1 + 2 * 3
def emptyArgs(): Unit = print() 
def oneParam(value: String): String = value
def manyParams(a: Int, b: Double, c: String, d: Unit): String = c
@main def shapes(): Unit =
  val first = expressionBody()
  val second = oneParam("x")
  val third = manyParams(first, 2.5, second, second)
  emptyArgs()
  print(third)
