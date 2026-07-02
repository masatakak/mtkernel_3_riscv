################################################################################
# micro T-Kernel 3.00  makefile   (QEMU RISC-V "virt", RV32)
################################################################################

GCC  := riscv32-unknown-elf-gcc
AS   := riscv32-unknown-elf-gcc
LINK := riscv32-unknown-elf-gcc

ARCHFLAGS := -march=rv32imac_zicsr_zifencei -mabi=ilp32 -mcmodel=medany

CFLAGS := $(ARCHFLAGS) -ffreestanding \
    -std=gnu11 \
    -O0 -g3 \
    -MMD -MP \

ASFLAGS := $(ARCHFLAGS) -ffreestanding \
    -x assembler-with-cpp \
    -O0 -g3 \
    -MMD -MP \

LFLAGS := $(ARCHFLAGS) -ffreestanding \
    -nostartfiles \
    -Wl,--no-warn-rwx-segments \
    -O0 -g3 \

LNKFILE := "../etc/linker/qemu_riscv/tkernel_map.ld"

include mtkernel_3/lib/libtm/sysdepend/qemu_riscv/subdir.mk
include mtkernel_3/lib/libtk/sysdepend/cpu/riscv_virt/subdir.mk
include mtkernel_3/lib/libtk/sysdepend/cpu/core/rv32/subdir.mk
include mtkernel_3/kernel/sysdepend/qemu_riscv/subdir.mk
include mtkernel_3/kernel/sysdepend/cpu/core/rv32/subdir.mk
