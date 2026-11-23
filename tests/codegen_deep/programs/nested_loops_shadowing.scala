import ifj26.*

@main def main(): Unit =
  var outer = 0
  var total = 0
  while outer < 4 do
    var inner = 0
    while inner < 3 do
      val term = outer * 10 + inner
      total = total + term
      if inner == 1 then
        val outer = 1000
        total = total + outer
      else
        ()
      inner = inner + 1
    outer = outer + 1
  print(total)
  print(",")
  print(outer)
  print("\n")
