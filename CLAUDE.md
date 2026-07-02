# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

μT-Kernel 3.0 is a real-time OS (RTOS) for small-scale embedded systems and IoT edge nodes, developed by TRON Forum. It is compliant with IEEE Standard 2050-2018 and highly compatible with μT-Kernel 2.0. The code is C (GNU C11) plus per-CPU assembly, licensed under T-License 2.2 (`docs/TEF000-219-200401.pdf`).

This repository is the kernel source only. Board Support Packages and ready-made IDE projects live in separate repos (`mtk3_bsp2`, `mtk3_bsp`, `mtk3_devenv`). Full specs: https://tron-forum.github.io/mtkernel_3/

## Building

The Makefile-based build lives in `build_make/`. It builds one board target at a time into a `.elf`.

```sh
cd build_make
# Edit makefile to pick the target (see TARGET below), then:
make            # produces mtkernel_3.elf and mtkernel_3.map
make clean
```

Selecting the target requires editing **two** places to agree:
1. `build_make/makefile` — set `TARGET` to one of `_IOTE_M367_`, `_IOTE_RX231_`, `_IOTE_STM32L4_`, `_IOTE_RZA2M_` (only one uncommented). This chooses which `build_make/iote_*.mk` fragment (compiler, CPU flags, linker script, sysdepend object lists) is included.
2. `config/config.h` — uncomment the matching `_IOTE_*_` macro so the C sources compile for the same board.

Cross-toolchains required per target (must be on `PATH`):
- `_IOTE_M367_` (Toshiba TX03, Cortex-M3) → `arm-none-eabi-gcc`
- `_IOTE_STM32L4_` (ST STM32L4, Cortex-M4) → `arm-none-eabi-gcc`
- `_IOTE_RZA2M_` (Renesas RZ/A2M, Cortex-A9) → `arm-none-eabi-gcc`
- `_IOTE_RX231_` (Renesas RX231, RXv2) → `rx-elf-gcc`

There is no test suite in this repo. Verification is done by flashing/running on target hardware or via the separate dev-environment projects. Application code goes in `kernel/usermain/usermain.c` (a weak-symbol stub by default).

## Configuration

All build-time configuration is compile-time macros in `config/` (there is no runtime config):
- `config/config.h` — target board, system area, `CNF_MAX_*` object counts (tasks, semaphores, etc.), stack sizes, parameter-check (`CHK_*`) toggles, feature switches (`USE_IMALLOC`, `USE_DBGSPT`, `USE_FPU`…).
- `config/config_func.h` — enable/disable kernel object types (semaphore, mutex, mailbox, message buffer, memory pools, rendezvous…). Disabling one drops its code.
- `config/config_device.h` — which device drivers (SER/ADC/IIC) are compiled in.
- `config/config_tm.h` — T-Monitor communication port.

`CNF_MAX_*` values statically size kernel object tables — changing them changes RAM footprint, not just limits.

## Architecture

### Three-layer system-dependent (sysdepend) design

Portability is the central design concern. Code is split into machine-independent core and machine-dependent layers selected by the target macro. The `sysdepend/` layering appears consistently under `kernel/`, `lib/libtk/`, `device/*/`, and `include/sys/`:

- **Board layer** `sysdepend/iote_<board>/` — the IoT-Engine board (clock setup, hardware init `hw_setting.c`, `devinit.c`, power save, board memory map).
- **CPU/chip layer** `sysdepend/cpu/<chip>/` — the specific MCU (e.g. `stm32l4`, `rx231`, `rza2m`, `tx03_m367`): interrupt vector table, chip timer, status/task context definitions.
- **CPU core/ISA layer** `sysdepend/cpu/core/<arch>/` — the instruction-set core (`armv7m`, `armv7a`, `rxv2`): context switch, dispatcher, low-level interrupt entry, typically with assembly.

`include/sys/machine.h` is the dispatch hub: it maps the `_IOTE_*_` macro to the right board `machine.h` and defines compiler abstractions (`WEAK_FUNC`, `Inline`, `Asm`, `Section`, `Noinit`, `Csym` for symbol-name mangling — note RX prefixes symbols with `_`).

Note `device/` and `include/sys/sysdepend/cpu/` contain chips (`rx65n`, `stm32h7`) that have no `build_make/iote_*.mk` target yet — driver/header support can exist ahead of a buildable board target.

### Include tree

- `include/tk/` — public μT-Kernel API (`tkernel.h`, `syscall.h`, `syslib.h`, `device.h`, `errno.h`, `typedef.h`). Application-facing.
- `include/tm/` — T-Monitor (debug console) API.
- `include/sys/` — system-internal definitions (`machine.h`, `sysdef.h`, `knldef.h`, `queue.h`), plus `sys/sysdepend/`.
- `kernel/knlinc/` — kernel-private headers (`kernel.h` is the master internal include; also `tstdlib.h`, freestanding `limits.h`/`longlong.h`).

### Kernel core (`kernel/`)

- `kernel/tkernel/` — machine-independent implementation of every service, one file per object type: `task.c`, `semaphore.c`, `mutex.c`, `eventflag.c`, `mailbox.c`, `messagebuf.c`, `rendezvous.c`, `mempool.c` (variable), `mempfix.c` (fixed), `timer.c`, `time_calls.c`, `device.c`/`deviceio.c` (device I/O subsystem), `int.c`, `power.c`, plus the scheduler (`ready_queue.h`, `wait.c`, `task_sync.c`). `check.h` centralizes the `CHK_*` parameter-validation macros.
- `kernel/sysinit/sysinit.c` — `knl_main()`: the boot sequence — init T-Monitor → Imalloc → devices → interrupts → kernel objects → system timer → create & start the initial task, then dispatch (no return).
- `kernel/inittask/inittask.c` — the initial task, which calls into user code.
- `kernel/usermain/usermain.c` — user application entry (weak stub).
- `kernel/tstdlib/` — freestanding subset of standard-library helpers used inside the kernel (no libc dependency).

### Libraries (`lib/`)

- `lib/libtk/` — μT-Kernel library: `kmalloc.c` (Imalloc internal allocator), fast locks (`fastlock.c`, `fastmlock.c`), plus its own `sysdepend/`.
- `lib/libtm/` — T-Monitor compatible library and a freestanding `printf` (`libtm_printf.c`) for debug output over the configured port.

### Devices (`device/`)

Device drivers under `device/<class>/` (`ser`, `adc`, `i2c`) each have common code plus `sysdepend/<chip>/` register-level implementations, glued by `device/common/drvif/`. The kernel's own device subsystem (`kernel/tkernel/device.c`) is the registration/I/O framework these drivers plug into.

## Conventions

- **`knl_` prefix**: kernel-internal global symbols are prefixed `knl_` when `ADD_PREFIX_KNL_TO_GLOBAL_NAME` is set (see `kernel/knlinc/kernel.h`), to avoid namespace collisions with application code. Public API keeps standard `tk_*` names.
- **System-call naming**: public services follow μT-Kernel naming — `tk_cre_tsk`, `tk_sta_tsk`, `tk_wai_sem`, etc. Return codes are `ER`/`E_*` from `include/tk/errno.h`.
- **Adding a new board/CPU port**: add parallel `sysdepend/` subtrees at the board / cpu / cpu-core layers, a `build_make/iote_<x>.mk` fragment, a linker script under `etc/linker/<board>/`, the corresponding `subdir.mk` object lists, a `_IOTE_<X>_` case in `include/sys/machine.h`, and wire the `TARGET` in `build_make/makefile` + `config/config.h`.
- **Version markers**: file headers and makefiles carry a `micro T-Kernel 3.00.xx` version string; these are cosmetic and not always in lockstep.
