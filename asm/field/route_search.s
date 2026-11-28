.syntax unified
.thumb
.global RouteSearch_SelectHook
.thumb_func
RouteSearch_SelectHook:
    movs r0, r4
    ldr r1, [sp, #40] @ encounter method
    lsls r1, r1, #24
    lsrs r1, r1, #24
    bl RouteSearch_FindSlot
    cmp r0, #0
    blt .Loriginal
    add r1, sp, #16
    strb r0, [r1]
    lsls r0, r0, #3
    adds r0, r4, r0
    ldr r1, [sp, #40]
    lsls r1, r1, #24
    bne .Lwater
    ldrh r7, [r0, #4]
    b .Loriginal
.Lwater:
    movs r1, r5
    ldr r3, =0x022478A5
    blx r3
    movs r7, r0
.Loriginal:
    add r0, sp, #16
    ldrb r0, [r0]
    lsls r0, r0, #3
    ldr r0, [r4, r0]
    cmp r0, #201
    ldr r3, =0x02247D45
    bx r3

.global RouteSearch_ConsumeHook
.thumb_func
RouteSearch_ConsumeHook:
    add r0, sp, #16
    ldrb r0, [r0]
    lsls r0, r0, #3
    ldr r0, [r4, r0]
    ldr r3, =gRouteSearch
    ldrh r1, [r3, #2]
    lsls r2, r0, #21
    lsrs r2, r2, #21
    cmp r1, r2
    bne .Lkeep
    movs r1, #0
    strh r1, [r3, #2]
.Lkeep:
    ldr r2, [sp, #44]
    movs r1, r7
    ldr r3, =0x02247D91
    bx r3
.pool
