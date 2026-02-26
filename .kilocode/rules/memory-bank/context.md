# Active Context: MicroOS + Next.js Starter Template

## Current State

**MicroOS Status**: ✅ Built, compiling, and verified running in QEMU
**Template Status**: ✅ Ready for development

A microscopic operating system (MicroOS) has been built from scratch in the `micro-os/` directory. It uses a nanokernel design with C and NASM Assembly, boots into 32-bit protected mode with a VESA linear framebuffer, and includes PS/2 mouse/keyboard input. The final binary is under 100KB.

## Recently Completed

- [x] Base Next.js 16 setup with App Router
- [x] TypeScript configuration with strict mode
- [x] Tailwind CSS 4 integration
- [x] ESLint configuration
- [x] Memory bank documentation
- [x] Recipe system for common features
- [x] MicroOS: 512-byte bootloader (NASM) with GDT, A20, VBE mode set
- [x] MicroOS: Kernel entry point (ASM bridge to C)
- [x] MicroOS: Nanokernel in C with framebuffer drawing (draw_pixel, draw_rect, clear_screen, draw_char, draw_string)
- [x] MicroOS: Desktop UI with taskbar, window, and desktop icon
- [x] MicroOS: PS/2 mouse support with movable cursor
- [x] MicroOS: PS/2 keyboard support (ESC redraws)
- [x] MicroOS: Linker script for 0x1000 load address
- [x] MicroOS: Makefile build system
- [x] MicroOS: Clean build with zero errors/warnings
- [x] MicroOS: Major kernel upgrade — double-buffered rendering, window management (create/close/focus/drag), start menu, multiple window types (Shell, About, System Info), clickable desktop icons, taskbar window buttons, alpha-blended shadows, gradient title bars, improved cursor with shadow
- [x] MicroOS: Fixed backbuffer allocation (static array → fixed address 0x200000) for QEMU compatibility
- [x] MicroOS: Verified running in QEMU with full desktop rendering

## Current Structure

| File/Directory | Purpose | Status |
|----------------|---------|--------|
| `src/app/page.tsx` | Home page | ✅ Ready |
| `src/app/layout.tsx` | Root layout | ✅ Ready |
| `src/app/globals.css` | Global styles | ✅ Ready |
| `.kilocode/` | AI context & recipes | ✅ Ready |
| `micro-os/src/boot.asm` | 512-byte bootloader | ✅ Built |
| `micro-os/src/entry.asm` | Kernel entry (ASM→C) | ✅ Built |
| `micro-os/src/kernel.c` | Nanokernel (UI, input, window mgmt) | ✅ Built |
| `micro-os/src/linker.ld` | Linker script | ✅ Built |
| `micro-os/Makefile` | Build system | ✅ Built |
| `micro-os/os.img` | Final disk image (100KB) | ✅ Built |

## Current Focus

MicroOS is complete and verified running in QEMU. The kernel binary is ~8.9KB, padded to 100KB disk image. Features: double-buffered rendering, draggable windows, start menu, clickable desktop icons, multiple window types.

## Quick Start Guide

### To add a new page:

Create a file at `src/app/[route]/page.tsx`:
```tsx
export default function NewPage() {
  return <div>New page content</div>;
}
```

### To add components:

Create `src/components/` directory and add components:
```tsx
// src/components/ui/Button.tsx
export function Button({ children }: { children: React.ReactNode }) {
  return <button className="px-4 py-2 bg-blue-600 text-white rounded">{children}</button>;
}
```

### To add a database:

Follow `.kilocode/recipes/add-database.md`

### To add API routes:

Create `src/app/api/[route]/route.ts`:
```tsx
import { NextResponse } from "next/server";

export async function GET() {
  return NextResponse.json({ message: "Hello" });
}
```

## Available Recipes

| Recipe | File | Use Case |
|--------|------|----------|
| Add Database | `.kilocode/recipes/add-database.md` | Data persistence with Drizzle + SQLite |

## Pending Improvements

- [ ] Add more recipes (auth, email, etc.)
- [ ] Add example components
- [ ] Add testing setup recipe

## Session History

| Date | Changes |
|------|---------|
| Initial | Template created with base setup |
