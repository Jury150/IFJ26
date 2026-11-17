import ifj26.*
def layout(x: Int): Int =
  var y = 0
  if x > 0 then
    while y < x do
      y = y + 1
    y
  else
    if x == 0 then
      y = 1
    else
      y = -x
    y
@main def layoutMain(): Unit =
  val answer = layout(3)
  print(answer)
