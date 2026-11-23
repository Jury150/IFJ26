import ifj26.*

def finish(): Unit =
  return print("finish\n")

@main def main(): Unit =
  val unit = print("start\n")
  print(unit)
  print("\n")
  finish()
  print("end\n")