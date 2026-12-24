* = $1000

lda #$FF ; Load the accumulator with FF

start
sta $90  ; Store the accumulator at 90 in the zero page
sta $8000 ; Store the accumulator at 8000 in memory
eor #$CC ; Exclusive OR the A register with CC
jmp start ; Go back and store again 