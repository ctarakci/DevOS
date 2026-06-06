# DevOS

This project is only for development purpose.\
It is developed in macOS environment with Limine bootloader and it is for x86_64 architecture.

---

## Requirements

```bash
brew install x86_64-elf-gcc x86_64-elf-binutils xorriso limine cmake
```

> **Important Note:** `limine` homebrew packet should be v12+  check it with`limine --version` command.

---

## Build and Run Operation

```bash
# For first operation
cmake -B build -DCMAKE_TOOLCHAIN_FILE=toolchain-x86_64.cmake

# Compile + build ISO and Run with QEMU
cmake --build build --target run

# build ISO only
cmake --build build --target iso
```

---

## Proje Architecture

```
DevOS/
├── boot/
│   ├── limine.conf       # Bootloader operation
│   └── linker.ld         # Kernel linker script
├── src/
│   └── main.cpp          # Kernel entry point
├── inc/
│   └── kernel.hpp
├── limine/               # Limine binary files (v12 updated.)
├── toolchain-x86_64.cmake
└── CMakeLists.txt
```

---

## ISO Yapısı

```
iso_root/
└── boot/
    ├── kernel.elf
    └── limine/
        ├── limine.conf
        ├── limine-bios.sys
        ├── limine-bios-cd.bin
        └── limine-uefi-cd.bin
```

---

Kernel boot olduğunda framebuffer'ı kırmızıya boyar (`0x00FF0000`) ve `hlt` döngüsüne girer.
