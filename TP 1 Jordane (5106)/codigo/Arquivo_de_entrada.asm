sub x3, x6, x2
or x5, x1, x4
srl x2, x3, x1
andi x1, x2, 10
lh x4, 0(x5)
sh x4, 4(x5)
beq x1, x2, 8
lb x6, 8(x5)
lw x7, 12(x6)
sw x5, 16(x7)
sb x3, 20(x4)
add x8, x5, x6
xor x9, x4, x2
addi x10, x1, 5
and x11, x2, x1
ori x12, x3, 0xFF
sll x13, x4, 2
bne x14, x15, 12