import ifj26.*

@main def main(): Unit =
  val t = true
  val f = false
  print(t)
  print("|")
  print(!t)
  print("|")
  print(t && f)
  print("|")
  print(t || f)
  print("|")
  print(!f && t || f)
  print("|")
  print(f || t && f)
  print("|")
  print(!(t && f))
  print("|")
  print(1 < 2 && 3 >= 4 || 5 != 6)
  print("|")
  print((1 < 2) == (2 < 1))
  print("|")
  print(t != f)
  print("|")
  print(!!t)
  print("|")
  print(-1 < 0 && !(2 * 3 == 7))
  print("\n")
