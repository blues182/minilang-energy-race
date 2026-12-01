mov v1 0
label L1
< t1 v1 3
jz t1 L2
mov v2 0
+ t2 v2 1
mov v2 t2
print v2
+ t3 v1 1
mov v1 t3
jmp L1
label L2
print v1
