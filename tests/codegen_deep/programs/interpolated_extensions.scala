import ifj26.*

def answer: Int = 42
def add(a: Int)(b: Int): Int = a + b
def twice(x: Int): Int = x * 2
def greet(who: String): String = s"hi $who"

@main def main(): Unit =
  val x = 5
  val word = "abcd"
  print(s"${twice(x) + 1}|${word.length}|$answer|${add(1)(2)}")
  print("|")
  print(s"${"}" + "x"}|${s"in$x"}")
  print("|")
  print(s"abc".length)
  print("|")
  print(s"a" + s"b$x" + "c")
  print("|")
  print(greet(s"n$x"))
  print("|")
  if s"$x" == "5" then
    print("eq")
  else
    print("ne")
  print("\n")
