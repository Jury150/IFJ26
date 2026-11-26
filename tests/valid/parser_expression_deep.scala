import ifj26.*

def deepExpression(a: Int, b: Int, c: Boolean, d: Boolean): Int =
  val nested = ((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((a + b))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))
  val precedence = -a * b + c.toInt - (a + b) / (c.toInt + 1) * (b - a)
  val unary = ---a + -(-b) - -a
  val logical = !c && (d || !c) && (c || d)
  val comparisons = a < b && b <= a + 1 || a > b && b >= a - 1
  val equality = (a + b) == (b + a) && a != b
  val leftAssociative = a - b - a - b - a - b - a - b - a - b - a - b - a - b
  return nested + precedence + unary + logical.toInt + comparisons.toInt + equality.toInt + leftAssociative

@main def deepExpressionMain(): Unit =
  val result = deepExpression(7, 3, true, false)
  print(result)
