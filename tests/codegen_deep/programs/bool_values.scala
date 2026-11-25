import ifj26.*

def isEven(n: Int): Boolean = n / 2 * 2 == n
def both(a: Boolean)(b: Boolean): Boolean = a && b
def negate(v: Boolean): Boolean =
  return !v
def describe(v: Boolean): String =
  if v then
    return "yes"
  else
    return "no"

@main def main(): Unit =
  var flag: Boolean = isEven(4)
  print(flag)
  print("|")
  flag = negate(flag)
  print(toStr(flag))
  print("|")
  print(describe(isEven(7)))
  print("|")
  print(both(true)(isEven(10)))
  print("|")
  print(flag == false)
  print("|")
  print(s"$flag/${!flag}/${3 > 2}")
  print("|")
  print(true.toString + flag.toString)
  print("|")
  print(toStr(1 == 1).length)
  print("\n")
