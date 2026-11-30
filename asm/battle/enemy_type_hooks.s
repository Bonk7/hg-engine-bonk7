.syntax unified
.thumb
.global EnemyTypes_LoadHook
.thumb_func
EnemyTypes_LoadHook:
    movs r0, r5
    bl EnemyTypes_OnLoad
    movs r0, r5
    adds r0, #37
    ldrb r0, [r0]
    ldr r1, [sp, #4]
    ldr r3, =0x02264C2D
    bx r3

.global EnemyTypes_FreeHook
.thumb_func
EnemyTypes_FreeHook:
    push {r4, lr}
    movs r4, r0
    ldr r3, =EnemyTypes_Stop
    blx r3
    movs r0, r4
    ldr r3, =0x02264B29
    blx r3
    ldr r3, =0x02264C71
    bx r3
.pool
