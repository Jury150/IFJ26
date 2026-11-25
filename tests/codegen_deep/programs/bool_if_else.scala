import ifj26.*

def sign(x: Int): String =
  var result = "positive"
  if x < 0 then
    result = "negative"
  else if x == 0 then
    result = "zero"
  result

def classify(x: Int): Unit =
  if x > 10 then
    print("big")
  else if x > 5 then
    print("medium")
  else if x > 0 then
    print("small")
  else
    print("none")

@main def main(): Unit =
  print(sign(0 - 3))
  print(",")
  print(sign(0))
  print(",")
  print(sign(8))
  print("|")
  classify(20)
  print(",")
  classify(7)
  print(",")
  classify(1)
  print(",")
  classify(0)
  print("|")
  val a = 1
  if a == 1 then
    if a == 2 then
      print("inner")
  else
    print("outer-else")
  print(",")
  if a == 2 then
    print("x")
  if a == 1 then
    print("only-then")
  print(",")
  if a == 3 then
    if a == 1 then
      print("y")
    else
      print("inner-else")
  else
    print("outer-else")
  print(",")
  var n = 0
  while !(n >= 3) do
    n = n + 1
  print(n)
  print("\n")
