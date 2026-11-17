################################################################################
# micro T-Kernel 3.00.07 — JASA1 RISC-V 32-bit (iote_swc1)
#   Copy of iote_qemu_rv32 (shares the rv32i CPU core layer)
################################################################################

GCC  := riscv32-unknown-elf-gcc
AS   := riscv32-unknown-elf-gcc
LINK := riscv32-unknown-elf-gcc
OBJCOPY := riscv32-unknown-elf-objcopy
OBJDUMP := riscv32-unknown-elf-objdump

CFLAGS := \
    -march=rv32i_zicsr -mabi=ilp32 \
    -ffreestanding \
    -std=gnu11 \
    -O0 -g3 \
    -MMD -MP \

ASFLAGS := \
    -march=rv32i_zicsr -mabi=ilp32 \
    -ffreestanding \
    -x assembler-with-cpp \
    -O0 -g3 \
    -MMD -MP \

LFLAGS := \
    -march=rv32i_zicsr -mabi=ilp32 \
    -ffreestanding \
    -nostartfiles \
    -O0 -g3 \

# td_hok_svc: route each tk_xxx call listed in svc_hook.S to its wrapper
LFLAGS += $(shell sed -n 's/^[[:space:]]*SVC_HOOK[[:space:]]\{1,\}\([a-z0-9_]\{1,\}\).*/-Wl,--wrap=\1/p' \
            ../kernel/sysdepend/cpu/core/rv32i/svc_hook.S)

LNKFILE := "../etc/linker/iote_swc1/tkernel_map.ld"

include mtkernel_3/lib/libtm/sysdepend/iote_swc1/subdir.mk
include mtkernel_3/lib/libtk/sysdepend/cpu/core/rv32i/subdir.mk
include mtkernel_3/kernel/sysdepend/iote_swc1/subdir.mk
include mtkernel_3/kernel/sysdepend/cpu/core/rv32i/subdir.mk

# All EXE_FILE
all2: $(EXE_FILE).hex $(EXE_FILE).lis

%.lis: %.elf
	$(OBJDUMP) -S $< > $@

%.hex: %.bin
	od -An -tx4 -w4 -v $< > $@

%.bin: %.elf
	$(OBJCOPY) -O binary $< $@

clip:
	xclip -sel clip < $(EXE_FILE).hex
