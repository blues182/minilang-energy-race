mov v1 0
mov t1 false
jz false L1
/ t2 1 v1
> t3 t2 0
mov t1 t3
label L1
print t1
mov t4 true
jnz true L2
/ t5 1 v1
> t6 t5 0
mov t4 t6
label L2
print t4
mov t7 true
jz true L3
mov t7 true
label L3
print t7
mov t8 false
jnz false L4
mov t8 true
label L4
print t8
