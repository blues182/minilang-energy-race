mov v1 0
label L1
> t1 v1 0
jz t1 L2
+ t2 v1 1
mov v1 t2
jmp L1
label L2
print v1
