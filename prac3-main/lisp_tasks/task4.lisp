; Compute 5! without recursion. The upper bound is exclusive.
(define n 5)
(define result 1)

(for (i 1 (+ n 1))
  (set! result (* result i)))

result ; 120
