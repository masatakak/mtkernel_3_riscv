# Porting μT-Kernel 3.0 to RISC-V (QEMU `virt`)

Implementation guide for adding a new target: **RISC-V running on the QEMU `virt` machine**.
This is a from-scratch ISA port (no existing RISC-V code in the tree), so it is the largest
class of port — you add a new **CPU-core/ISA layer** in addition to the usual CPU-chip and
board layers.

The guide assumes the target decisions below; adjust names if you prefer.

| Concept        | Value chosen here            | Notes |
|----------------|------------------------------|-------|
| Target macro   | `_QEMU_RISCV32_`             | mirrors `_IOTE_*_`; wired in `build_make/makefile` + `config/config.h` |
| Board dir      | `qemu_riscv`                 | QEMU `virt` memory map + SoC devices (CLINT/PLIC/UART) |
| CPU/chip dir   | `riscv_virt`                 | the "SoC": CLINT timer, PLIC, vector/trap table glue |
| CPU-core dir   | `rv32`                       | RV32I base ISA: trap entry, context switch, dispatcher |
| Privilege mode | **Machine mode (M-mode)**    | simplest for QEMU `virt`; no MMU/paging needed |
| Console        | NS16550A UART @ `0x1000_0000`| for T-Monitor (`tm_com.c`) |
| Timer          | CLINT `mtime`/`mtimecmp`     | system tick |
| Ext. interrupts| PLIC @ `0x0c00_0000`         | UART etc. (optional for first bring-up) |

> RV64 is a straightforward variant later: change `INT_BITWIDTH` to 64, XLEN load/store
> width in assembly (`sw`→`sd`), and `-march`/`-mabi`. Do RV32 first.

---

## 0. Read these existing files first

The **RXv2 and ARMv7-A ports are the best templates** because, like RISC-V M-mode, they
own the whole trap/reset path (ARMv7-M relies on a hardware NVIC and is less analogous).
Every file you write has a direct counterpart in an existing arch — copy its structure and
the `#ifdef CPU_CORE_xxx` guard idiom, then rewrite the machine-specific body.

- ISA layer template: [kernel/sysdepend/cpu/core/armv7a/](../kernel/sysdepend/cpu/core/armv7a/)
  (`sysdepend.h`, `cpu_cntl.c`, `cpu_task.h`, `cpu_status.h`, `dispatch.S`, `interrupt.c`,
  `int_asm.S`, `exc_entry.S`, `exc_hdl.c`, `reset_hdl.S`, `reset_main.c`, `vector_tbl.S`,
  `offset.h`, `sys_timer.h`)
- CPU-chip layer template: [kernel/sysdepend/cpu/rza2m/](../kernel/sysdepend/cpu/rza2m/)
- Board layer template: [kernel/sysdepend/iote_rza2m/](../kernel/sysdepend/iote_rza2m/)
- Header trees: [include/sys/sysdepend/](../include/sys/sysdepend/) (`machine.h`/`sysdef.h`/`profile.h` at each of the three layers)
- libtk sysdepend: [lib/libtk/sysdepend/cpu/core/armv7a/](../lib/libtk/sysdepend/cpu/core/armv7a/) and `.../cpu/rza2m/`
- libtm console: [lib/libtm/sysdepend/iote_rza2m/tm_com.c](../lib/libtm/sysdepend/iote_rza2m/tm_com.c)
- Linker script: [etc/linker/iote_rza2m/tkernel_map.ld](../etc/linker/iote_rza2m/tkernel_map.ld)
- Boot flow (machine-independent): [kernel/sysinit/sysinit.c](../kernel/sysinit/sysinit.c) — `knl_main()`

---

## 1. Understand the boot & dispatch contract

The machine-independent kernel calls into your sysdepend code at fixed symbols. Your port
exists to satisfy exactly this contract:

**Boot path** (see `reset_main.c` template):
```
reset vector (asm) → set up stack → reset_main()
    → knl_startup_hw()          # board: clocks/UART minimal, done in M-mode
    → copy .data, zero .bss
    → set knl_lowmem_top / knl_lowmem_limit   # for Imalloc (USE_IMALLOC)
    → main()  == knl_main()  in sysinit.c
        → libtm_init() → knl_init_Imalloc() → knl_init_device()
        → knl_init_interrupt()   # you implement (PLIC/CLINT setup + vector table)
        → knl_init_object() → knl_timer_startup()
        → tk_cre_tsk(initial) → tk_sta_tsk → knl_force_dispatch()  # never returns
```

**Symbols your ISA layer must export** (see [armv7a/sysdepend.h](../kernel/sysdepend/cpu/core/armv7a/sysdepend.h) and [kernel/knlinc/kernel.h](../kernel/knlinc/kernel.h)):

| Symbol | Where | Purpose |
|--------|-------|---------|
| `Reset_Handler` | `reset_hdl.S` | first instruction after QEMU loads the ELF |
| `reset_main` | `reset_main.c` | C bring-up, calls `main()` |
| `knl_startup_hw` / `knl_shutdown_hw` / `knl_restart_hw` | board `hw_setting.c` | HW init/fini |
| `knl_dispatch_entry` | `dispatch.S` | normal task switch (invoked via trap/`ecall`) |
| `knl_dispatch_to_schedtsk` | `dispatch.S` | forced dispatch (first task launch, no context to save) |
| `knl_init_interrupt` | `interrupt.c` | init interrupt controller + vector tables |
| `knl_define_inthdr` | `interrupt.c` | backs `tk_def_int()` |
| `knl_intvec_tbl[]`, `knl_hll_inthdr_tbl[]` | `interrupt.c` | dynamic handler tables sized `N_INTVEC` |
| `knl_hll_inthdr` | `int_asm.S` | trampoline that wraps a C ("high-level language") handler |
| `knl_timer_handler` | (kernel) | you wire the CLINT tick to call this |
| `CTXB` type + `knl_setup_context`/`knl_setup_stacd`/`knl_cleanup_context` | `sysdepend.h`, `cpu_task.h` | task context block & initial stack frame |
| `knl_set_reg`/`knl_get_reg` | `cpu_cntl.c` | back `tk_set_reg`/`tk_get_reg` |
| `knl_tmp_stack[]`, `knl_taskindp` | `cpu_cntl.c` | temp stack for forced dispatch; task-independent flag |

---

## 2. Files to create (grouped by layer)

### 2a. CPU-core / ISA layer — `rv32` (the bulk of the work)

Create `kernel/sysdepend/cpu/core/rv32/` with:

- **`reset_hdl.S`** — reset entry. Set `mtvec` to the trap vector, initialize `sp` to the
  top of the boot stack (from linker), clear `mstatus.MIE`, then jump to `reset_main`.
  (QEMU `virt` enters at the ELF entry point in M-mode with `mhartid` in `a0`; park harts
  != 0 in a `wfi` loop.)
- **`reset_main.c`** — copy from [armv7a/reset_main.c](../kernel/sysdepend/cpu/core/armv7a/reset_main.c) almost verbatim; the `.data`/`.bss`/Imalloc-bounds logic is generic.
- **`trap_entry.S`** (analogue of armv7a `exc_entry.S`) — the single `mtvec` trap handler.
  RISC-V has one trap entry; you demux on `mcause`:
  - MSB set → interrupt. `mcause & 0xff == 7` → machine timer (CLINT); `== 11` → machine
    external (PLIC). Save caller-saved regs to the current task's stack, call the handler
    trampoline, restore, `mret`.
  - MSB clear → exception (incl. `ecall`). `mcause == 11` (M-mode ecall) is how syscalls /
    dispatch requests enter — read the request code (e.g. in `a7`) and branch to
    `knl_dispatch_entry` etc., mirroring how ARM uses `svc` numbers in `knl_svcvec_tbl`.
- **`dispatch.S`** — the heart of the port. Port [armv7a/dispatch.S](../kernel/sysdepend/cpu/core/armv7a/dispatch.S):
  - `knl_dispatch_entry`: save callee-saved regs to current `sp`, store `sp` into
    `knl_ctxtsk->tskctxb.ssp`, then fall into the scheduler loop.
  - Scheduler loop: if `knl_schedtsk == NULL`, enable interrupts and `wfi` (low-power),
    retry; else load its `ssp`, restore regs, return to task.
  - `knl_dispatch_to_schedtsk`: forced first-dispatch — switch to `knl_tmp_stack`, set
    `knl_ctxtsk = NULL`, jump into the same restore path.
  - Use `csrr`/`csrw` on `mstatus.MIE` for the DI/EI critical sections (replaces ARM `cpsid`).
- **`cpu_task.h`** — define `SStackFrame` = the exact layout your `trap_entry.S` pushes for a
  task's initial frame, and implement `knl_setup_context` (build a dormant frame whose
  `mepc`=`tcb->task`, `mstatus`=M-mode+MIE-enabled-on-mret), `knl_setup_stacd` (put `stacd`
  in `a0`, `tcb->exinf` in `a1`), `knl_cleanup_context`. Also define `DORMANT_STACK_SIZE`.
- **`cpu_status.h`** — `CPUStatus`/`isTaskIndependent()`/`isDI()` etc. as used by the kernel.
- **`cpu_cntl.c`** — `knl_set_reg`/`knl_get_reg` reading/writing the `SStackFrame`; `knl_tmp_stack`,
  `knl_taskindp`. Copy the armv7a shape and remap register names to `x1..x31`.
- **`interrupt.c`** — `knl_init_interrupt` (wire `INTNO_SYSTICK` to `knl_timer_handler`, init
  PLIC priorities/enables if used), `knl_define_inthdr`, the `knl_intvec_tbl`/`knl_hll_inthdr_tbl`
  arrays. RISC-V has no big hardware IRQ vector, so `N_INTVEC` covers PLIC source IDs.
- **`int_asm.S`** — `knl_hll_inthdr` trampoline (looks up `knl_hll_inthdr_tbl[intno]`, calls it
  with interrupts arranged per the μT-Kernel handler contract).
- **`exc_hdl.c`** — default handlers for non-interrupt traps (illegal instruction, load/store
  fault…): print via T-Monitor and halt, mirroring `exc_hdr.c`.
- **`sys_timer.h`** — CLINT-based tick. `knl_start_hw_timer` programs `mtimecmp = mtime +
  (TIMER_PERIOD_ms * COUNT_PER_SEC / 1000)` and sets `mie.MTIE`; `knl_clear_hw_timer_interrupt`
  re-arms `mtimecmp` (CLINT has no separate ack — bumping `mtimecmp` clears the pending bit);
  `knl_get_hw_timer_nsec` reads `mtime` delta; `knl_terminate_hw_timer` clears `mie.MTIE`.
- **`offset.h`** — byte offsets into `TCB` used by the `.S` files (`TCB_tskctxb`, `CTXB_ssp`, …).
  **These are hand-maintained and must match `struct task_control_block` in
  [kernel/knlinc/kernel.h](../kernel/knlinc/kernel.h) for your XLEN.** Verify with a
  `static_assert`/`offsetof` check or a small host program after any TCB change.
- **`sysdepend.h`** — the `IMPORT` declarations above + the `CTXB` typedef (`{ void *ssp; }`).
- **`vector_tbl.c`** (optional) — if you use CLINT vectored mode; otherwise the single
  `mtvec` direct-mode handler in `trap_entry.S` is enough.

### 2b. CPU-chip layer — `riscv_virt`

Create `kernel/sysdepend/cpu/riscv_virt/` (thin; QEMU `virt` is the "SoC"):
- `cpu_status.h`, `cpu_task.h`, `sys_timer.h`, `sysdepend.h` — mostly `#include` the `rv32`
  core versions plus any SoC-level glue (CLINT/PLIC base addresses live in `sysdef.h`, below).

### 2c. Board layer — `qemu_riscv`

Create `kernel/sysdepend/qemu_riscv/`:
- **`hw_setting.c`** — `knl_startup_hw` (bring up UART enough for early messages; on QEMU
  little else is needed), `knl_shutdown_hw` (QEMU `virt` poweroff via the SiFive test device
  at `0x0010_0000`), `knl_restart_hw`.
- **`devinit.c`** — `knl_init_device` (register/init built-in devices; can be near-empty first).
- **`cpu_clock.c`**, **`power_save.c`** — port from `iote_rza2m`; on QEMU `power_save` can be
  `wfi`, `cpu_clock` trivial (fixed CLINT frequency).
- `cpu_status.h`, `cpu_task.h`, `sys_timer.h`, `sysdepend.h` — include the chip/core versions.

### 2d. Headers — `include/sys/sysdepend/`

Create three parallel `machine.h` / `sysdef.h` / `profile.h` sets (follow the chain used by
rza2m: board→cpu→core, each `#include`-ing the next):
- `include/sys/sysdepend/qemu_riscv/` — `machine.h` defines `QEMU_RISCV`, `CPU_RISCV_VIRT`,
  `CPU_CORE_RV32`, `TARGET_DIR qemu_riscv`, `KNL_SYSDEP_PATH qemu_riscv`, then includes
  the cpu machine.h.
- `include/sys/sysdepend/cpu/riscv_virt/` — includes core `machine.h`; `sysdef.h` defines
  **`COUNT_PER_SEC`** (QEMU `virt` CLINT = `10000000` = 10 MHz), CLINT/PLIC/UART base
  addresses, `N_INTVEC` (PLIC source count, e.g. 128), `INTNO_SYSTICK`, `INTPRI_SYSTICK`,
  `MIN/MAX_TIMER_PERIOD`.
- `include/sys/sysdepend/cpu/core/rv32/` — `machine.h` sets `ALLOW_MISALIGN 0`,
  `INT_BITWIDTH 32`, `BIGENDIAN 0`; `sysdef.h` defines `mstatus`/`mcause`/`mie` bit masks,
  `N_SVCHDR`, DI/EI helpers, `TMP_STACK_SIZE`.

### 2e. Library sysdepend

- `lib/libtk/sysdepend/cpu/core/rv32/` — `int_rv32.c` (DI/EI, `knl_dispatch`), `wusec_rv32.c`
  (micro-wait busy loop). Port from `.../core/armv7a/`.
- `lib/libtk/sysdepend/cpu/riscv_virt/` — `int_*.c`, `ptimer_*.c` (physical timer via CLINT
  `mtime`, if `USE_PTMR`).
- `lib/libtm/sysdepend/qemu_riscv/tm_com.c` — **NS16550A** driver: `tm_com_init`,
  `tm_snd_dat` (poll LSR THRE bit 5, write THR), `tm_rcv_dat` (poll LSR DR bit 0, read RBR).
  Base `0x1000_0000`. Much simpler than the SCIFA example in the rza2m `tm_com.c`.

### 2f. Linker script

Create `etc/linker/qemu_riscv/tkernel_map.ld`. QEMU `virt` RAM starts at `0x8000_0000`
(default 128 MiB). ENTRY should be your `Reset_Handler`. Keep the same section names the
generic code references (`_data_org`, `_data_start/_end`, `_bss_start/_end`, `_HeapStart`,
`__tmp_stack_start`) — grep the templates. Place `.text` (with the reset vector first) at
`0x8000_0000` so QEMU's `-bios none -kernel elf` jumps straight into it.

---

## 3. Build wiring

1. **`build_make/iote_qemu_riscv.mk`** (new fragment; name is free but keep the pattern):
   ```make
   GCC  := riscv64-unknown-elf-gcc      # or riscv32-... ; use -mabi=ilp32 -march=rv32imac
   AS   := riscv64-unknown-elf-gcc
   LINK := riscv64-unknown-elf-gcc
   CFLAGS  := -march=rv32imac -mabi=ilp32 -mcmodel=medany -ffreestanding -std=gnu11 -O0 -g3 -MMD -MP
   ASFLAGS := -march=rv32imac -mabi=ilp32 -x assembler-with-cpp -ffreestanding -O0 -g3 -MMD -MP
   LFLAGS  := -march=rv32imac -mabi=ilp32 -mcmodel=medany -nostartfiles -ffreestanding -O0 -g3
   LNKFILE := "../etc/linker/qemu_riscv/tkernel_map.ld"
   include mtkernel_3/lib/libtm/sysdepend/qemu_riscv/subdir.mk
   include mtkernel_3/lib/libtk/sysdepend/cpu/riscv_virt/subdir.mk
   include mtkernel_3/lib/libtk/sysdepend/cpu/core/rv32/subdir.mk
   include mtkernel_3/kernel/sysdepend/qemu_riscv/subdir.mk
   include mtkernel_3/kernel/sysdepend/cpu/riscv_virt/subdir.mk
   include mtkernel_3/kernel/sysdepend/cpu/core/rv32/subdir.mk
   ```
2. **`build_make/mtkernel_3/.../subdir.mk`** — add an `OBJS +=`/`C_DEPS +=` list for every new
   directory (copy an existing `subdir.mk` and swap the `.o` names; **remember `.S` files** —
   look at how armv7a's `subdir.mk` lists `dispatch.o`, `exc_entry.o`, etc.).
3. **`build_make/makefile`** — add:
   ```make
   #TARGET := _QEMU_RISCV32_
   ...
   ifeq ($(TARGET), _QEMU_RISCV32_)
   include iote_qemu_riscv.mk
   endif
   ```
4. **`config/config.h`** — add `//#define _QEMU_RISCV32_` to the target list.
5. **`include/sys/machine.h`** — add the dispatch case:
   ```c
   #ifdef _QEMU_RISCV32_
   #include "sysdepend/qemu_riscv/machine.h"
   #define Csym(sym) sym          /* RISC-V GCC does not prefix symbols with '_' */
   #endif
   ```
   (Also confirm the `#ifdef __GNUC__` block's `Section`/`Noinit`/`WEAK_FUNC` macros work as-is
   — they do for RISC-V GCC.)

To build: uncomment `_QEMU_RISCV32_` in **both** `build_make/makefile` and `config/config.h`,
then `cd build_make && make`.

---

## 4. Run under QEMU

```sh
qemu-system-riscv32 -machine virt -bios none -nographic \
    -kernel build_make/mtkernel_3.elf
# RV64 variant: qemu-system-riscv64, -march=rv64gc/-mabi=lp64
```
`-nographic` routes the NS16550A UART to your terminal, where T-Monitor output appears.
Add `-s -S` to wait for a GDB attach (`riscv64-unknown-elf-gdb build_make/mtkernel_3.elf`,
`target remote :1234`) for single-stepping the reset/trap path.

---

## 5. Recommended bring-up order (incremental, testable)

1. **Boot to C + UART.** Get `reset_hdl.S` → `reset_main` → a raw NS16550A putchar. Confirm a
   banner prints in QEMU. Defer the kernel (`main()`) until this works.
2. **T-Monitor.** Finish `tm_com.c` so `tm_printf` works; set `config_tm.h` to the serial port.
3. **Traps.** Install `mtvec`/`trap_entry.S`; deliberately trigger an illegal instruction and
   confirm `exc_hdl.c` prints `mcause`/`mepc`. Nothing else works until traps are solid.
4. **First dispatch.** Implement `cpu_task.h` frame + `dispatch.S` `knl_dispatch_to_schedtsk`.
   Success = the initial task (`usermain`) runs.
5. **Context switch via `ecall`.** `knl_dispatch_entry`: create two tasks that `tk_slp_tsk`/
   `tk_wup_tsk` each other.
6. **Timer tick.** CLINT `mtimecmp` + `sys_timer.h`; verify `tk_dly_tsk` delays correctly and
   the system time advances.
7. **PLIC + `tk_def_int`.** Wire the UART RX interrupt through PLIC → `knl_hll_inthdr` last;
   polled console is fine before this.

---

## 6. RISC-V-specific gotchas

- **`offset.h` must track the TCB.** Any change to `struct task_control_block` (or XLEN) shifts
  these byte offsets and silently corrupts context switches. Add an `offsetof` static check.
- **`Csym`.** RISC-V GCC does *not* prefix symbols with `_` (unlike RX). Define `Csym(x)` as `x`.
- **CLINT tick has no ACK register.** "Clearing" the timer interrupt = writing the next
  `mtimecmp`. If you forget, the tick re-fires immediately (interrupt storm).
- **`mret` restores `mstatus.MIE` from `MPIE`.** Build your dormant frame so a task starts with
  interrupts enabled after the first `mret`; get the `mstatus.MPP=M`, `MPIE=1` bits right.
- **`mscratch`** is the idiomatic place to stash the kernel/trap stack pointer across traps;
  use it in `trap_entry.S` to distinguish task-context vs. task-independent traps (mirrors the
  role of ARM's banked SP / `knl_taskindp`).
- **Atomics / `-march`.** If you enable `USE_...` features needing atomics, include `a` in
  `-march` (`rv32imac`). Match `-mabi` to `-march` or the linker will reject objects.
- **Alignment.** `ALLOW_MISALIGN 0`; QEMU may emulate misaligned access but real HW traps.
- **Nested vs. non-nested interrupts.** Start non-nested (leave `mstatus.MIE=0` inside the
  handler) — simplest and matches the other ports' default behavior.

---

## 7. Definition of done

- `make` produces `mtkernel_3.elf` for `_QEMU_RISCV32_` with no source edits outside the new
  files + the 5 wiring points in §3.
- `qemu-system-riscv32 -machine virt -bios none -nographic -kernel mtkernel_3.elf` prints the
  T-Monitor banner, runs `usermain`, and a two-task `tk_slp_tsk`/`tk_wup_tsk` ping-pong plus a
  `tk_dly_tsk` delay behave correctly.
- No new warnings from `-Wall` on the new files.
