import ifj26.*

def strings(text: String): String =
  val empty = ""
  val escaped = "quote: \" slash: \\ newline: \n tab: \t"
  val multiline = """first line
second line with \" and \\
third line"""
  if text == empty then
    return escaped
  else
    return multiline

@main def literalEdges(): Unit =
  val zero = 0
  val decimal = 0.0
  val exponent = 1.25e-10
  val positiveExponent = 9E+8
  val text = strings("")
  print(text)
