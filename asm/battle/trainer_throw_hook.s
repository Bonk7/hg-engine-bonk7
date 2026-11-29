.syntax unified
.thumb

.global PlayerAppearance_TrainerThrowHook
.thumb_func
PlayerAppearance_TrainerThrowHook:
    // r0 is the backpic ID. Added portraits use Ethan's animation cells,
    // so use his throw offsets for them. The native table ends at ID 14.
    cmp r0, #14
    bls 1f
    movs r0, #0
1:
    str r0, [r4, #0xc]
    movs r0, r6
    ldr r3, =0x0223A7E1 // BattleSystem_GetBattleType
    bl 2f
    ldr r3, =0x0225A305
    bx r3
2:
    bx r3
.pool
