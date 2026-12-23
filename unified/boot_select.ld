/* one flash sector: vector table, image definition, then the selector itself */
MEMORY
{
    FLASH(rx) : ORIGIN = 0x10000000, LENGTH = 4k
}

ENTRY(bootSelect)

SECTIONS
{
    .text : {
        KEEP(*(.vectors))
        KEEP(*(.image_def))
        *(.text*)
    } > FLASH

    /DISCARD/ : { *(.ARM.attributes) *(.comment) *(.note*) }
}
