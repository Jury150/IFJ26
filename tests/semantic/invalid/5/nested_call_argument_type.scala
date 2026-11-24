import ifj26.*

def identity(value: Int): Int = value

@main def app(): Unit =
  val result = identity(1 + identity("wrong type"))
  print(result)
