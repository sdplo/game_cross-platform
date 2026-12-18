# Одноадресная ВМ. Вводим целые числа до первого нуля.
        ld zero     # A = 0
        st sum      # sum = A

 loop:  get         # A = следующее число
        jz done
        add sum
        st sum
        j loop

 done:  ld sum
        put
        halt

 zero:  const
 sum:   const
