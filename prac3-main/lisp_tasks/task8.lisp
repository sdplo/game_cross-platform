; Mandelbrot set in a 100 by 40 terminal grid.
(define width 100)
(define height 40)
(define max-iterations 55)

; Return the first escape iteration, or -1 at the iteration limit.
; (a, b) is the current z; (cx, cy) is the fixed point c.
(define escape-count
  (lambda (cx cy a b iteration)
    (if (> (+ (* a a) (* b b)) 4)
        iteration
        (if (= iteration max-iterations)
            -1
            (escape-count cx cy
                          (+ (- (* a a) (* b b)) cx)
                          (+ (* 2 a b) cy)
                          (+ iteration 1))))))

(define shade
  (lambda (steps)
    (if (= steps -1) "@"
        (if (< steps 4) " "
            (if (< steps 6) "."
                (if (< steps 8) ":"
                    (if (< steps 12) "-"
                        (if (< steps 18) "+"
                            (if (< steps 28) "*" "#")))))))))

; Sample x in [-2.18, 1] and y in [-1.24, 1.24].
(for (row 0 height)
  (define cy (* 1.24 (/ (- (- height 1) (* 2 row)) (- height 1))))
  (for (col 0 width)
    (define cx (+ -2.18 (* 3.18 (/ col (- width 1)))))
    (display (shade (escape-count cx cy 0 0 0))))
  (write-ascii 10))
