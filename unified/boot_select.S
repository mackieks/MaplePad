// RP2350 boot selector for the unified UF2. RP2350A and RP2350B use the same UF2
// family but different MaplePad wiring, so both images are installed and this
// starts the one matching the chip package. It uses no RAM and runs from flash

#include "pico.h"
#include "boot/picobin.h"
#include "hardware/regs/addressmap.h"
#include "hardware/regs/m33.h"
#include "hardware/regs/resets.h"
#include "hardware/regs/sysinfo.h"

.syntax unified
.cpu cortex-m33
.thumb

.section .vectors, "a"
.p2align 2
.word SRAM_END
.word bootSelect

// the bootrom only starts an image that carries an IMAGE_DEF in its first 4 KiB
.section .image_def, "a"
.p2align 2
.word PICOBIN_BLOCK_MARKER_START
.byte PICOBIN_BLOCK_ITEM_1BS_IMAGE_TYPE
.byte 1 // words
.hword PICOBIN_IMAGE_TYPE_IMAGE_TYPE_AS_BITS(EXE) | PICOBIN_IMAGE_TYPE_EXE_SECURITY_AS_BITS(S) | PICOBIN_IMAGE_TYPE_EXE_CPU_AS_BITS(ARM) | PICOBIN_IMAGE_TYPE_EXE_CHIP_AS_BITS(RP2350)
.byte PICOBIN_BLOCK_ITEM_2BS_LAST
.hword 1 // words of items above
.byte 0
.word 0 // no other blocks
.word PICOBIN_BLOCK_MARKER_END

.section .text, "ax"
.global bootSelect
.type bootSelect, %function
.thumb_func
bootSelect:
    // SYSINFO must be out of reset before the package can be read
    ldr r0, =(RESETS_BASE + REG_ALIAS_CLR_BITS)
    ldr r1, =RESETS_RESET_SYSINFO_BITS
    str r1, [r0, #RESETS_RESET_OFFSET]
    ldr r0, =RESETS_BASE
1:
    ldr r2, [r0, #RESETS_RESET_DONE_OFFSET]
    tst r2, r1
    beq 1b

    ldr r0, =SYSINFO_BASE
    ldr r1, [r0, #SYSINFO_PACKAGE_SEL_OFFSET]
    ldr r0, =(XIP_BASE + MAPLEPAD_RP2350B_SLOT)
    tst r1, #SYSINFO_PACKAGE_SEL_BITS // 1 = QFN60 (RP2350A), 0 = QFN80 (RP2350B)
    beq 2f
    ldr r0, =(XIP_BASE + MAPLEPAD_RP2350A_SLOT)
2:

    // enter the image as the bootrom would: its vector table, stack and reset handler
    ldr r1, =(PPB_BASE + M33_VTOR_OFFSET)
    str r0, [r1]
    movs r1, #0
    msr msplim, r1
    ldr r1, [r0]
    ldr r2, [r0, #4]
    msr msp, r1
    dsb
    isb
    bx r2

.ltorg
