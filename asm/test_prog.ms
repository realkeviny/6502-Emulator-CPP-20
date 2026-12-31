* = $1000

lda #00 ; Load the accumulator with 00
sta $42 ; Store the A register at some zero page address

start
inc $42
ldx $42
inx
jmp start ; Go back and store again 