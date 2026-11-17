import ifj26.*
def single(x: Int): Int =
  if x > 0 then
    x
  else
    -x
@main def singleMain(): Unit =
  val result = single(1)
  print(result)
