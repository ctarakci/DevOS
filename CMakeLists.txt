cmake_minimum_required(VERSION 3.20)

project(MyOS C CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


set(CMAKE_C_COMPILER /opt/homebrew/bin/x86_64-elf-gcc)
set(CMAKE_CXX_COMPILER /opt/homebrew/bin/x86_64-elf-g++)

set(CMAKE_C_FLAGS "-ffreestanding -O2 -Wall -Wextra -mno-red-zone -mno-mmx -mno-sse -mno-sse2 -mcmodel=kernel")
set(CMAKE_CXX_FLAGS "-ffreestanding -O2 -Wall -Wextra -fno-exceptions -fno-rtti -mno-red-zone -mno-mmx -mno-sse -mno-sse2 -mcmodel=kernel")

set(CMAKE_EXE_LINKER_FLAGS "-T${CMAKE_SOURCE_DIR}/boot/linker.ld -nostdlib")

file(GLOB_RECURSE SRC
    src/*.cpp
    src/*.c
)

# Embed font.psf as a binary object using objcopy
set(FONT_PSF  ${CMAKE_SOURCE_DIR}/fonts/font.psf)
set(FONT_OBJ  ${CMAKE_BINARY_DIR}/font.o)

find_program(OBJCOPY x86_64-elf-objcopy REQUIRED)

add_custom_command(
    OUTPUT  ${FONT_OBJ}
    DEPENDS ${FONT_PSF}
    # Run objcopy from the fonts directory so the symbol names become
    # _binary_font_psf_start / _binary_font_psf_end / _binary_font_psf_size
    COMMAND ${OBJCOPY}
        -I binary
        -O elf64-x86-64
        -B i386:x86-64
        --rename-section .data=.rodata,alloc,load,readonly,data,contents
        font.psf
        ${FONT_OBJ}
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/fonts
    COMMENT "Embedding font.psf -> font.o"
)

add_executable(kernel.elf ${SRC} ${FONT_OBJ})

target_include_directories(kernel.elf PRIVATE
    ${CMAKE_SOURCE_DIR}/inc
    ${CMAKE_SOURCE_DIR}/limine
)

set(ISOROOT ${CMAKE_BINARY_DIR}/iso_root)
set(LIMINE_DIR ${CMAKE_SOURCE_DIR}/limine)

add_custom_command(TARGET kernel.elf POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory ${ISOROOT}/boot/limine

    COMMAND ${CMAKE_COMMAND} -E copy
        $<TARGET_FILE:kernel.elf>
        ${ISOROOT}/boot/kernel.elf

    COMMAND ${CMAKE_COMMAND} -E copy
        ${LIMINE_DIR}/limine-bios.sys
        ${ISOROOT}/boot/limine/limine-bios.sys

    COMMAND ${CMAKE_COMMAND} -E copy
        ${LIMINE_DIR}/limine-bios-cd.bin
        ${ISOROOT}/boot/limine/limine-bios-cd.bin

    COMMAND ${CMAKE_COMMAND} -E copy
        ${LIMINE_DIR}/limine-uefi-cd.bin
        ${ISOROOT}/boot/limine/limine-uefi-cd.bin

    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_SOURCE_DIR}/boot/limine.conf
        ${ISOROOT}/boot/limine/limine.conf
)

find_program(XORRISO xorriso REQUIRED)

add_custom_target(iso
    DEPENDS kernel.elf

    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_SOURCE_DIR}/boot/limine.conf
        ${ISOROOT}/boot/limine/limine.conf

    COMMAND ${XORRISO}
        -as mkisofs
        -b boot/limine/limine-bios-cd.bin
        -no-emul-boot
        -boot-load-size 4
        -boot-info-table
        --efi-boot boot/limine/limine-uefi-cd.bin
        -efi-boot-part
        --efi-boot-image
        -o ${CMAKE_BINARY_DIR}/os.iso
        ${ISOROOT}

    COMMAND limine bios-install ${CMAKE_BINARY_DIR}/os.iso
)

find_program(QEMU qemu-system-x86_64 REQUIRED)

add_custom_target(run
    DEPENDS iso

    COMMAND ${QEMU}
        -cdrom ${CMAKE_BINARY_DIR}/os.iso
        -m 512M
        -device virtio-vga
        -display cocoa,zoom-to-fit=on
        -no-reboot
        -no-shutdown
)
