import ifj26.*

def nested(n: Int): Int =
  var result = 0
  var i = 0
  while i < n do
    if i == 0 then
      result = result + 1
    else
      if i != 1 then
        result = result + i
      else
        result = result - 1
    i = i + 1
  return result

@main def controlFlowEdges(): Unit =
  val value = nested(10)
  print(value)
