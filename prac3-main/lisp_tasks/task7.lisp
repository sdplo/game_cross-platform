; Create and update a vector, then filter and map it.
(define numbers (vector 1 2 3 4 5 0))
(vector-set! numbers 5 6)
(vector-ref numbers 5)   ; 6
(vector-length numbers)  ; 6

; This lambda captures the cutoff from its enclosing call.
(define greater-than (lambda (cutoff) (lambda (x) (> x cutoff))))
(define selected (filter (greater-than 3) numbers))
selected                ; #(4 5 6)

(define squares (map (lambda (x) (* x x)) selected))
squares                 ; #(16 25 36)
numbers                 ; #(1 2 3 4 5 6)
