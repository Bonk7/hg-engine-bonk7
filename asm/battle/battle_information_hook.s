.syntax unified
.thumb
.global BattleInformation_InputHook
.thumb_func
BattleInformation_InputHook:
    movs r0, r5
    bl BattleInformation_HandleInput
    cmp r0, #0
    beq native_input
    movs r0, #0
    mvns r0, r0
    pop {r3-r7, pc}
native_input:
    ldr r0, [r4, #20]
    ldr r3, =0x02025225
    blx r3
    movs r7, r0
    movs r0, #0
    ldr r3, =0x02266BD9
    bx r3
.pool
