import ifj26.*
@main def app(): Unit =
  val line = readLine()
  val size = strLength(line)
  val part = subStr(line, 0, size)
  val code = ord(part, 0)
  val ch = chr(code)
  val number = toInt(10.5)
  val text = toStr(number)
  print(ch)
  print(number)
  print(text)
