import ifj26.*

@main def main(): Unit =
  var i = 0
  while i < 4 do
    if i == 2 then
      return
    else
      print(i)
      print("\n")
    i = i + 1
  print("Toto sa nesmie vypisat\n")