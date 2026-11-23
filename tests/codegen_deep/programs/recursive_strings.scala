import ifj26.*

def reverse(text: String): String =
  val length = strLength(text)
  if length <= 1 then
    return text
  else
    val tail = subStr(text, 1, length)
    val reversed = reverse(tail)
    val head = subStr(text, 0, 1)
    return reversed + head

@main def main(): Unit =
  val result = reverse("abcdefgh")
  val empty = reverse("")
  val single = reverse("X")
  print(result)
  print("|")
  print(empty)
  print("|")
  print(single)
  print("\n")
