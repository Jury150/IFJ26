import ifj26.*

def search(target: Int): Int =
  var row = 0
  while row < 5 do
    var column = 0
    while column < 5 do
      val sum = row + column
      if sum == target then
        return row * 10 + column
        print("BAD_AFTER_RETURN")
      else
        ()
      column = column + 1
    row = row + 1
  return -1

@main def main(): Unit =
  val found = search(3)
  val missing = search(99)
  print(found)
  print(",")
  print(missing)
  print("\n")
