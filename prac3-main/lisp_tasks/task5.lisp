; Star field. Quoted symbols carry Tk color names or RGB hex codes.
(define width 800)
(define height 500)
(define sky-window (make-window))
(define sky (make-canvas sky-window width height '#080e21))

(for (i 0 360)
  (define x (+ 5 (rnd (- width 10))))
  (define y (+ 5 (rnd (- height 10))))
  (define brightness (rnd 100))
  (if (< brightness 75)
      (point sky x y (if (< brightness 45) '#53678c '#9cafd3))
      (if (< brightness 97)
          (circle sky x y (+ 1 (rnd 2)) '#c7d9ff)
          (oval sky (- x 2) (- y 3) (+ x 2) (+ y 3) '#fff1cb))))

(update sky-window)
(mainloop sky-window)
