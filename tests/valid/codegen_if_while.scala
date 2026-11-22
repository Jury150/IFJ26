import ifj26.*

@main def main(): Unit =
  var i = 0
  while i < 4 do
    if i < 2 then
      val text = "A"
      print(text)
    else
      val text = "B"
      print(text)
    i = i + 1
  print("\n")