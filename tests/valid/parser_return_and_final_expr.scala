import ifj26.*
def early(x: Int): Int =
  if x == 0 then
    return 10
  else
    val y = x + 1
    y
  x
@main def returnMain(): Unit =
  val result = early(2)
  print(result)
