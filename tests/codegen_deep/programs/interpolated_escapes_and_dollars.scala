import ifj26.*

@main def main(): Unit =
  val a = 1
  val b = 2
  val a_b1 = "x"
  print(s"tab\tback\\slash\"quote\"")
  print("|")
  print(s"$$")
  print("|")
  print(s"$$$a")
  print("|")
  print(s"")
  print("|")
  print(s"plain")
  print("|")
  print(s"$a$b")
  print("|")
  print(s"$a_b1.")
  print("|")
  print(s"""a\tb ""quoted"" $a""")
  print("\n")
