import ifj26.*

def f(a: Boolean, b: Boolean): Boolean = a && !b || (a == b)

@main def main(): Unit =
  val x = 3
  if x > 1 then
    print(1)
  else if x > 2 then
    print(2)
  else if x > 3 then
    print(3)
  else
    print(4)
  if (x < 1) || (x > 2) && !(x == 3) then
    print(5)
  while false || x < 0 do
    print(6)
  if true then
    if false then
      print(7)
    else if true then
      print(8)
  print(f(true, false))
