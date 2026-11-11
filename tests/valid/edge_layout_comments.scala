import ifj26.*

// Leading, trailing, and inline comments around declarations.
def layout(value: Int): Int = // expression body comment
  val first = value /* inline comment */ + 1
  /* nested block comment start
     still in comment /* nested */ end */
  val second = first * 2
  return second

@main def layoutEdges(): Unit =

  val result = layout(3)

  print(result) // trailing comment
