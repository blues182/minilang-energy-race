* t2 3 4
+ t1 2 t2
print t1
+ t3 2 3
* t4 t3 4
print t4
not t5 false
mov t6 t5
jz t5 L1
>= t7 9 8
mov t8 t7
jnz t7 L2
== t9 0 1
mov t8 t9
label L2
mov t6 t8
label L1
print t6
