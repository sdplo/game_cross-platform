; Read one datum and extract values by section and key.
(define config (read-data "config.lisp"))

(define config-get
  (lambda (section key)
    ((lambda (group)
       (if group
           ((lambda (entry) (if entry (cadr entry) #f))
            (assq key (cadr group)))
           #f))
     (assq section config))))

(display "Название: ")
(display (config-get 'application 'title))
(display "\nЗвёзд: ")
(display (config-get 'application 'stars))
(display "\nШирина: ")
(display (config-get 'window 'width))
(display "\nВысота: ")
(display (config-get 'window 'height))
(display "\nОписание: ")
(display (config-get 'application 'description))
(display "\n")
