import ifj26.*

def safe(): Int =
  return 7
  val bad = chr(128)

@main def main(): Unit =
  if 1 == 1 then
    print("A")
  else
    val bad = subStr("x", 0, 2)
    print(bad)
  while 1 > 2 do
    val bad = chr(128)
    print(bad)
  val result = safe()
  print(result)
  print("\n")
