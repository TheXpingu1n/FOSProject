# FOS — Faculty Operating System

<div align="center">

**A 32-bit x86 educational operating system built for the FCIS-ASU Operating Systems course**

[![C](https://img.shields.io/badge/Language-C-blue.svg)](https://en.wikipedia.org/wiki/C_(programming_language))
[![Architecture](https://img.shields.io/badge/Architecture-x86_32-bit-lightgrey.svg)](https://en.wikipedia.org/wiki/X86)
[![Emulator](https://img.shields.io/badge/Emulator-Bochs-orange.svg)](https://bochs.sourceforge.io/)
[![Course](https://img.shields.io/badge/Course-FCIS--ASU-green.svg)](https://github.com/TheXpingu1n/FOSProject)

[Overview](#-overview) · [Features](#-features) · [Quick Start](#-quick-start) · [Architecture](#-architecture) · [Kernel Commands](#-kernel-command-reference) · [Testing](#-testing) · [Contributing](#-contributing)

</div>

---

## 📌 Overview

**FOS (Faculty Operating System)** is a small 32-bit operating system developed as part of the Operating Systems course at **Faculty of Computers and Information Sciences, Ain Shams University (FCIS-ASU)**.

The project is based on the JOS operating-system laboratory model and is organized as an evolving kernel and user-space environment. It explores the internals that make a modern OS work: physical and virtual memory management, demand paging, kernel and user heaps, process environments, scheduling, synchronization, traps, system calls, shared memory, and disk-backed page files.

> [!NOTE]
> FOS is an educational kernel, not a production operating system. Its source intentionally includes TODO sections and course lab exercises, and some modules or test scenarios may depend on specific assignments or build configurations.

---

## ✨ Features

| Area | Implemented concepts |
|---|---|
| **Boot & initialization** | 32-bit bootloader, kernel entry sequence, console setup, CPU/PIC initialization, and subsystem startup |
| **Memory management** | Physical frame management, paging, kernel virtual memory, working sets, and page-directory/page-table operations |
| **Kernel heap** | Kernel heap allocation with configurable placement strategies |
| **User heap** | Dynamic allocation API with first-fit, best-fit, next-fit, worst-fit, and custom-fit strategies |
| **Demand paging** | Page faults, working-set tracking, page-file storage, buffering, and page replacement |
| **Page replacement** | FIFO, CLOCK, modified CLOCK, nth-chance CLOCK, LRU, and optimal replacement policies |
| **Processes** | User environments, loading, execution, exit cleanup, environment free logic, and process priority |
| **Scheduling** | Round Robin, MLFQ, BSD, and Priority Round Robin scheduling implementations |
| **Concurrency** | Kernel semaphores, spinlocks, sleep locks, channels, and synchronization test programs |
| **Shared memory** | Shared-page creation, sharing, permissions, allocation, and process cleanup |
| **System interface** | Trap handling, syscalls, console I/O, disk I/O, and a kernel command prompt |
| **User programs** | Fibonacci, factorial, sorting, heap tests, memory tests, scheduler tests, concurrency demos, and course scenarios |

---

## 🧱 Architecture

```mermaid
flowchart LR
    Boot[Boot Sector] --> Kernel[FOS Kernel]
    Kernel --> CPU[CPU & Interrupts]
    Kernel --> Memory[Memory Subsystem]
    Kernel --> Scheduler[Scheduler]
    Kernel --> Disk[Disk / Page File]
    Kernel --> Console[Kernel Console]

    Memory --> VM[Paging & Working Sets]
    Memory --> KH[Kernel Heap]
    Memory --> UH[User Heap]
    Disk --> PF[Page Replacement]

    Scheduler --> RR[RR]
    Scheduler --> MLFQ[MLFQ]
    Scheduler --> BSD[BSD]
    Scheduler --> PRIRR[Priority RR]

    Kernel --> Syscalls[System Calls & Traps]
    Syscalls --> User[User Environments]
    User --> Programs[User Programs]
    User --> Sync[Semaphores / Channels / Locks]
```

### Repository layout

```text
FOSProject/
├── boot/              # 16-bit boot sector and 32-bit kernel handoff
├── kern/
│   ├── cmd/           # Kernel command prompt and command implementations
│   ├── conc/          # Semaphores, spinlocks, sleep locks, and channels
│   ├── cons/          # Console and low-level output
│   ├── cpu/           # CPU setup, interrupts, clock, context switching, scheduler
│   ├── disk/          # Page-file manager and disk-backed storage
│   ├── mem/           # Physical memory, paging, heaps, and shared memory
│   ├── proc/          # Environment/process management and priority control
│   ├── tests/         # Kernel test harnesses
│   └── trap/          # Trap entry, fault handling, and system calls
├── lib/               # User-space runtime library and syscall wrappers
├── inc/               # Shared kernel/user headers
├── user/              # User programs and course test scenarios
├── conf/              # Lab and environment configuration
├── .bochsrc           # Bochs machine and disk-image configuration
├── GNUmakefile        # Build rules and image creation
└── coding             # JOS/FOS coding conventions
```

---

## 🚀 Quick Start

### Prerequisites

You need a 32-bit cross-compilation toolchain, GNU Make, Perl, Bochs, and a native 32-bit-capable build environment.

The Makefile currently expects these commands:

| Tool | Expected name |
|---|---|
| C compiler | `i386-elf-gcc` |
| Assembler | `i386-elf-as` |
| Archiver | `i386-elf-ar` |
| Linker | `i386-elf-ld` |
| Object copy | `i386-elf-objcopy` |
| Object dump | `i386-elf-objdump` |
| Symbol tool | `i386-elf-nm` |
| Emulator | `bochs` |

The build also requires:

- GNU Make
- Perl
- Native `gcc` with 32-bit support
- Bochs configured for VGA/x86 emulation

Verify the essentials before building:

```bash
i386-elf-gcc --version
i386-elf-ld --version
bochs --version
make --version
perl --version
```

### Clone

```bash
git clone https://github.com/TheXpingu1n/FOSProject.git
cd FOSProject
```

### Build

```bash
make
```

The build creates:

```text
obj/kern/kernel
obj/boot/boot
obj/kern/bochs.img
```

To remove generated build files:

```bash
make clean
```

### Run

From the project root:

```bash
make bochs
```

The Makefile builds `obj/kern/bochs.img` and starts Bochs with `display_library: nogui`. You can also run Bochs directly:

```bash
bochs -q
```

The included `.bochsrc` configures 256 MB of RAM, an ATA hard disk backed by `./obj/kern/bochs.img`, the bundled BIOS/VGA ROMs, and real-time clock synchronization.

At the FOS kernel prompt, enter `help` to list available commands and loaded programs.

---

## 🛠️ Toolchain Notes

FOS originally used the JOS-style cross toolchain and has been ported in the repository toward modern GCC builds. `Readme_Project_Port_To_ModernGCC.txt` contains the original migration reference links.

The compiler configuration uses:

```make
-m32 -pipe -fgnu89-inline -O0 -fno-builtin
-fno-stack-protector -gstabs -ggdb -g3
```

If a system toolchain without the `i386-elf-` prefix emits ELF32-i386 binaries, adjust `GCCPREFIX` in `conf/env.mk` as described in that file.

For a toolchain installed outside `PATH`, export or configure the prefix before running Make:

```bash
export PATH="/path/to/i386-elf-toolchain/bin:$PATH"
make clean
make
```

### Linux

Use an i386-elf cross-toolchain and install Make, Perl, Bochs, and GDB packages provided by your distribution. Package names vary, so verify that the final compiler and binary utility names match the Makefile.

### Windows

The repository includes legacy helper scripts:

- `bochscon.bat` — opens a command prompt and launches Bochs
- `FOS_Developer_Console.bat` — provides a developer-console entry point

These scripts expect a compatible MinGW/Cygwin-style environment with the cross-toolchain located under adjacent `bin` and `opt/cross/bin` directories.

---

## 🎮 Kernel Command Reference

The kernel command prompt supports diagnostics, process control, memory operations, scheduling, page replacement, heap strategies, and test execution.

### General

| Command | Description |
|---|---|
| `help` | Display commands and loaded user programs |
| `kernel_info` | Display kernel virtual/physical address ranges and size |
| `meminfo` | Print RAM information |
| `printall` | List loaded environments |
| `runall` | Run all loaded environments |
| `killall` | Terminate all environments |
| `kill <env>` | Terminate a specific environment |
| `cls` | Clear the kernel console |

### Run programs

```text
run fos_helloWorld
run fib
run matops
run priRR_fib
```

Use `help` to see the complete dynamically populated program table.

### Scheduling

| Command | Description |
|---|---|
| `schedRR <quantum>` | Select Round Robin |
| `schedMLFQ <levels> <q1> [q2...]` | Select Multi-Level Feedback Queue |
| `schedBSD <levels> <quantum>` | Select BSD scheduling |
| `schedPRIRR <priorities> <quantum> <threshold>` | Select Priority Round Robin |
| `sched?` | Print the active scheduling algorithm |
| `setStarvThr <threshold>` | Set the starvation threshold |
| `setPri <env> <priority>` | Set an environment priority |

### Page replacement

| Command | Description |
|---|---|
| `fifo` | FIFO |
| `clock` | CLOCK |
| `modclock` | Modified CLOCK |
| `optimal` | Optimal |
| `lru <parameter>` | LRU |
| `nclock <type> <N>` | Nth-chance CLOCK |
| `rep?` | Print the active replacement policy |

### Heap strategies

User heap:

```text
uhfirstfit
uhbestfit
uhnextfit
uhworstfit
uhcustomfit
uheap?
```

Kernel heap:

```text
khcontalloc
khfirstfit
khbestfit
khnextfit
khworstfit
khcustomfit
kheap?
```

### Memory, sharing, and tests

Representative commands include:

| Command | Description |
|---|---|
| `ap [address] [zero]` | Allocate a user page |
| `fp <virtual-address>` | Free a page |
| `gpt <virtual-address>` | Inspect/create page-table information |
| `sm <virtual-address>` | Show mapping information |
| `v2p <virtual-address>` | Find the corresponding physical address |
| `p2v <physical-address>` | Find a virtual address |
| `shr <env1> <env2>` | Share pages between environments |
| `asp <va1> <va2>` | Allocate a shared page |
| `sr <source-va> <destination-va> ...` | Share virtual ranges |
| `tst <test-name> [arguments...]` | Run a kernel test |

Hexadecimal addresses are generally supplied where the command implementation expects machine addresses.

---

## 🧪 Testing

Kernel tests are compiled from `kern/tests/` and selected through the `tst` kernel command. The test suite covers:

- Kernel heap allocation and freeing
- Dynamic allocation
- Page placement and invalid accesses
- FIFO, CLOCK, modified CLOCK, optimal, and LRU page replacement
- User-heap allocation and custom-fit behavior
- Shared memory
- Kernel semaphores and channels
- Sleep locks
- CPU scheduling
- Environment cleanup and process exit

Examples:

```text
tst kheap CF kmalloc blk
tst kheap CF kfree blk
tst dynalloc init
tst dynalloc alloc
run tpp 20
run tclock1 11
run tlru 11
```

Tests and command implementations may be lab-specific. If a test uses a module that has not been completed, disable or replace its TODO implementation and rebuild before adding it to an autograding flow.

---

## 🐞 Debugging

FOS includes a `.gdbinit` that connects GDB to Bochs at:

```text
localhost:1234
```

Start Bochs, then run an i386 ELF-aware GDB build:

```bash
i386-elf-gdb obj/kern/kernel
```

For traceable kernel debugging, the build emits:

```text
obj/kern/kernel.asm
obj/kern/kernel.sym
```

Useful Bochs state files include:

```text
bochs.log
bochs.out
stdout
```

---

## ⚙️ Build Configuration

Main configuration files:

- `GNUmakefile` — compiler, linker, image, and target configuration
- `conf/env.mk` — tool prefix and build environment options
- `conf/lab.mk` — lab identity and setup variables
- `.bochsrc` — Bochs CPU, RAM, disk, ROM, clock, and boot configuration
- `kern/Makefrag` — kernel executable and disk-image rules

The project is currently configured for:

| Setting | Value |
|---|---|
| Architecture | 32-bit x86 |
| CPU count | 1 |
| Emulated RAM | 256 MB |
| Compiler optimization | `-O0` |
| Hard disk image | `obj/kern/bochs.img` |
| Boot device | Disk |
| Kernel build mode | Debug (`-gstabs -ggdb -g3`) |

Adjust these values only after understanding the corresponding boot, linker, and memory-layout assumptions.

---

## 🧭 Development Notes

- Follow the conventions in [`coding`](coding).
- New C functions in source code use the repository's lower-case underscore naming style.
- Use tabs for beginning-of-line indentation.
- Keep preprocessor macros uppercase.
- Kernel headers guard against inclusion by user code.
- Run `make clean && make` after changing headers or build flags.
- Generated files live in `obj/` and are ignored by Git.

For modern-GCC-related compatibility notes, see [`Readme_Project_Port_To_ModernGCC.txt`](Readme_Project_Port_To_ModernGCC.txt).

---

## 🤝 Contributing

Contributions are welcome in the form of bug fixes, test coverage, documentation improvements, and completed lab modules.

Before submitting a change:

1. Start from a clean build.
2. Keep the kernel and user-library changes independent where possible.
3. Document public kernel or syscall behavior.
4. Use the existing naming and formatting conventions.
5. Rebuild with `make clean && make`.
6. Boot the image in Bochs and test the affected command or user program.

```bash
git checkout -b feature/my-improvement
# Make changes
make clean
make
make bochs
```

---

## 📚 Course Context

FOS is a practical implementation project for the **Operating Systems** course at **FCIS-ASU**. It draws on classic JOS-style kernel education and expands it with FCIS course modules and test programs covering memory, scheduling, paging, shared memory, concurrency, and process lifecycle management.

---

## 📄 License

The repository does not currently define a license file. Until one is explicitly added, the source should be treated as source code with no general permission for reuse or redistribution beyond the repository's own context.
