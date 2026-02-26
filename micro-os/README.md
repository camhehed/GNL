# MicroOS — Microscopic Operating System

A bare-metal nanokernel OS built from scratch in C and NASM Assembly.
Boots in under one second. Total binary size under 100KB.

## Architecture

```
┌─────────────────────────────────────┐
│           Linear Frame Buffer       │
│         (1024x768 @ 32bpp)          │
├─────────────────────────────────────┤
│         Nanokernel (C)              │
│  ┌─────────┐ ┌──────────┐          │
│  │ Drawing  │ │ PS/2 I/O │          │
│  │ Engine   │ │ (Mouse + │          │
│  │          │ │ Keyboard)│          │
│  └─────────┘ └──────────┘          │
├─────────────────────────────────────┤
│      Kernel Entry (ASM bridge)      │
├─────────────────────────────────────┤
│   Bootloader (512 bytes, Sector 0)  │
│   - Real Mode → Protected Mode     │
│   - GDT Setup                       │
│   - VBE Framebuffer Init            │
│   - Disk Load                       │
└─────────────────────────────────────┘
```

## Features

- **Nanokernel design** — kernel handles only memory and screen output
- **32-bit Protected Mode** with GDT
- **Linear Frame Buffer** via VESA/VBE (1024x768, 32-bit color)
- **Pixel-level drawing** — draw_pixel, draw_rect, clear_screen, draw_char, draw_string
- **PS/2 mouse support** — movable cursor
- **PS/2 keyboard support** — ESC key redraws screen
- **Simple desktop UI** — taskbar, window, desktop icon
- **No dependencies** — pure C and NASM, no libc, no external libraries
- **~4KB kernel** — padded to 100KB disk image

## File Structure

```
micro-os/
├── Makefile            # Build script
├── README.md           # This file
├── os.img              # Output disk image (after build)
└── src/
    ├── boot.asm        # 512-byte bootloader (NASM)
    ├── entry.asm       # Kernel entry point (ASM → C bridge)
    ├── kernel.c        # Nanokernel (framebuffer, UI, input)
    └── linker.ld       # Linker script (loads at 0x1000)
```

## Build

### Prerequisites

- `nasm` — Netwide Assembler
- `gcc` with 32-bit support (`gcc-multilib`)
- `ld` — GNU linker
- `make`

### Commands

```bash
make            # Build os.img
make clean      # Remove build artifacts
make run        # Build and run in QEMU
```

## Run

```bash
qemu-system-i386 -drive format=raw,file=os.img -m 32M
```

## Constraints Met

| Constraint | Status |
|-----------|--------|
| Nanokernel design | ✅ |
| 32-bit Protected Mode | ✅ |
| Linear Frame Buffer (no text mode) | ✅ |
| C and NASM only | ✅ |
| No comments in code | ✅ |
| No external libraries | ✅ |
| PS/2 mouse + keyboard | ✅ |
| Binary under 100KB | ✅ (~4.5KB actual) |
| Sub-second boot | ✅ |
| No multitasking | ✅ |
| No file system | ✅ |
