import ifj26.*

@main def main(): Unit =
  var i = 0
  var checksum = 0
  while i <= 127 do
    val character = chr(i)
    val code = ord(character, 0)
    val length = strLength(character)
    if code == i then
      if length == 1 then
        checksum = checksum + code
      else
        print("BAD_LENGTH")
    else
      print("BAD_CODE")
    i = i + 1
  print(checksum)
  print("\n")
