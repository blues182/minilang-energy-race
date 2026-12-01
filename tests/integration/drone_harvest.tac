mov v1 0
mov v1 1
mov v2 0
mov v2 1
mov v3 0
mov v3 2
mov v4 0
mov v4 3
mov v5 0
mov v5 4
mov v6 0
mov v6 5
mov v7 0
mov v7 6
mov v8 0
mov v8 7
mov v9 0
mov v9 v2
mov v10 0
label L1
< t1 v10 v1
jz t1 L2
mov v11 0
label L3
< t2 v11 5
jz t2 L4
print v6
< t3 v11 4
jz t3 L5
print v9
label L5
+ t4 v11 1
mov v11 t4
jmp L3
label L4
- t6 v1 1
< t5 v10 t6
jz t5 L6
print v5
label L6
== t7 v9 v2
jz t7 L7
mov v9 v3
jmp L8
label L7
mov v9 v2
label L8
+ t8 v10 1
mov v10 t8
jmp L1
label L2
print v8
print v8
label L9
> t9 v10 0
jz t9 L10
mov v12 0
label L11
< t10 v12 5
jz t10 L12
print v7
< t11 v12 4
jz t11 L13
print v9
label L13
+ t12 v12 1
mov v12 t12
jmp L11
label L12
> t13 v10 1
jz t13 L14
print v4
label L14
== t14 v9 v2
jz t14 L15
mov v9 v3
jmp L16
label L15
mov v9 v2
label L16
- t15 v10 1
mov v10 t15
jmp L9
label L10
