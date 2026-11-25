import ifj26.*

def f(x: String): String = x

@main def main(): Unit =
  var x = 1
  var y = s"$x"
  y = s"${x}" + y
  print(f(s"a$x"))
  s"statement $x"
  while s"$x" != "2" do
    x = 2
  print(s"""end""")
