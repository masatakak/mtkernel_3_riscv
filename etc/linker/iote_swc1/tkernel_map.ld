/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Linker script: SWC1 RV32I  (cs0-only, unified memory)
 *
 *    All sections live in the single cs0 QSPI PSRAM (0x00000000, 16 MB).
 *    LMA == VMA for every section, so no ROM→RAM copy is needed at startup.
 *
 *    Layout:
 *      0x01000000  .boot_entry   "j _start"
 *      0x01000040  .vector       interrupt table (64-byte aligned)
 *      0x01000084+ .text / .rodata / .data  (code + initialised data)
 *                  .bss          (zero-init, NOLOAD)
 *                  stack (64 KB)
 *                  _end          (heap base, used by knl_startup_hw)
 *----------------------------------------------------------------------
 */

OUTPUT_ARCH(riscv)
ENTRY(_start)

MEMORY
{
    MEM (rwx) : ORIGIN = 0x01000000, LENGTH = 1M
}

/*
 * Separate PT_LOAD segments so no single segment is simultaneously
 * writable and executable (avoids the linker's "RWX LOAD segment" warning).
 * VMA stays contiguous within cs0 (LMA == VMA preserved); the linker only
 * pads file offsets to satisfy segment alignment.
 *   text   : R + E  (boot, vector table, code)
 *   rodata : R      (read-only data)
 *   data   : R + W  (initialised + zero data, stack, heap)
 */
PHDRS
{
    text   PT_LOAD FLAGS(5);   /* R E */
    rodata PT_LOAD FLAGS(4);   /* R   */
    data   PT_LOAD FLAGS(6);   /* R W */
}

SECTIONS
{
    . = 0x01000000;

    /* Boot trampoline: single "j _start" at reset vector */
    .boot_entry :
    {
        KEEP(*(.boot_entry))
    } > MEM :text

    /* Vectored interrupt table — 64-byte aligned */
    . = ALIGN(64);
    .vector :
    {
        _vector_table = .;
        KEEP(*(.vector))
        KEEP(*(.vector.*))
    } > MEM :text

    /* Code */
    .text :
    {
        *(.text.startup)
        *(.text)
        *(.text.*)
        *(.gnu.linkonce.t.*)
    } > MEM :text

    /* Read-only data */
    .rodata :
    {
        *(.rodata)
        *(.rodata.*)
        *(.gnu.linkonce.r.*)
    } > MEM :rodata

    . = ALIGN(4);

    /* _data_lma == _data_start because LMA == VMA (unified memory).
     * The startup copy loop is skipped when it sees _data_lma == _data_start. */
    _data_lma = .;

    .data :
    {
        _data_start = .;
        *(.data_vector)         /* dynamic interrupt vector table */
        *(.data)
        *(.data.*)
        *(.gnu.linkonce.d.*)
        _data_end = .;
    } > MEM :data

    /* Non-initialised persistent data (survives warm reset) */
    .noinit (NOLOAD) :
    {
        *(.noinit)
        *(.noinit.*)
    } > MEM :data

    /* Zero-initialised data */
    .bss (NOLOAD) :
    {
        _bss_start = .;
        *(.bss)
        *(.bss.*)
        *(COMMON)
        _bss_end = .;
    } > MEM :data

    . = ALIGN(16);

    /* Initial system stack (64 KB) */
    _stack_bottom = .;
    . += 0x10000;
    _stack_top = .;

    . = ALIGN(16);

    /* Heap / kernel work area starts here */
    _end = .;
}
