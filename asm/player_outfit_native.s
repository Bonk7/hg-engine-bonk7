.syntax unified
.thumb

.global PlayerOutfit_GetVanillaSprite
.thumb_func
PlayerOutfit_GetVanillaSprite:
    @ Resume the native sprite lookup after the hooked prologue.
    push {r3, lr}
    cmp r1, #0
    bne .Lfemale
    cmp r0, #14
    bhi .Linvalid
    ldr r2, =0x0205C8A3
    bx r2
.Lfemale:
    ldr r2, =0x0205C90B
    bx r2
.Linvalid:
    ldr r2, =0x0205C979
    bx r2
.pool
