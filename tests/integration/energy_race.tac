mov v1 0
mov v2 0
mov v3 0
mov v1 2
mov v2 1
mov v3 1
mov v4 0
mov v5 0
mov v6 0
mov v4 5
label L1
< t1 v6 3
jz t1 L2
mov v7 0
== t2 v6 0
jz t2 L3
mov v7 v1
jmp L4
label L3
== t3 v6 1
jz t3 L5
mov v7 v2
jmp L6
label L5
mov v7 v3
label L6
label L4
== t4 v7 1
mov t5 t4
jnz t4 L8
== t6 v7 2
mov t5 t6
label L8
mov t7 t5
jz t5 L9
>= t8 v4 v7
mov t7 t8
label L9
jz t7 L7
+ t9 v5 v7
mov v5 t9
- t10 v4 v7
mov v4 t10
label L7
+ t11 v6 1
mov v6 t11
jmp L1
label L2
mov v8 false
>= t12 v5 5
mov v8 t12
print v5
print v4
print v8
