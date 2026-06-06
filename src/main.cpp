#include <stddef.h>
#include <stdint.h>
#include <limine.h>
#include "framebuffer.hpp"
#include "terminal.hpp"
#include "psf_font.hpp"

const char *my_name = "CEMAL TARAKCI";

#define DEBUG(msg) g_terminal->printf("[DEBUG] %s:%d - %s\n", __FILE__, __LINE__, msg)
#define INFO(msg, ...) g_terminal->printf("[INFO] " msg "\n", ##__VA_ARGS__)
#define ERROR(msg) g_terminal->printf("[ERROR] %s\n", msg)

extern "C" const uint8_t _binary_font_psf_start[];
extern "C" const uint8_t _binary_font_psf_end[];

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t limine_requests_start_marker[4] = {
    0xf6b8f4b39de7d1ae, 0xfab91a6940fcb9cf,
    0x785c6ed015d3e316, 0x181e920a7852b9d9
};

__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[3] = {
    0xf9562b2d5c95a6c8, 0x6a7b384944536bdc, 3
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request fb_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0,
    .response = nullptr
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST,
    .revision = 0,
    .response = nullptr
};

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t limine_requests_end_marker[2] = {
    0xadc0e0531bb10d03, 0x9572709f31764c62
};


static DoubleBufferedFramebuffer *g_display = nullptr;
static Terminal *g_terminal = nullptr;

extern "C" void _start()
{
    // base revision[2] == 0 means bootloader accepted our revision
    if (limine_base_revision[2] != 0)
        while (1) asm volatile("hlt");

    auto resp = fb_request.response;

    if (!resp || resp->framebuffer_count < 1)
        while (1) asm volatile("hlt");

    auto fb = resp->framebuffers[0];

    g_display = new  DoubleBufferedFramebuffer(
        fb->address,
        fb->width,
        fb->height,
        fb->pitch,
        fb->bpp
    );

    PSFFont font;
    if (!font.load_embedded(_binary_font_psf_start)) {
        // Font yüklenemedi, arka buffer'a kırmızı ekran çiz
        auto& back = g_display->get_back_buffer();
        back.clear(Framebuffer::Color(255, 0, 0));
        g_display->swap_buffers();
        while(1) { asm volatile("hlt"); }
    }

    g_terminal = new Terminal(*g_display, font);
    g_terminal->set_color(Framebuffer::Color(0, 255, 0), Framebuffer::Color(0, 0, 0));
    g_terminal->write_line("=== DevOS v0.1 ===");
    g_terminal->write_line("");
    
    g_terminal->set_color(Framebuffer::Color(255, 255, 255), Framebuffer::Color(0, 0, 0));
    
    uint64_t total_ram = 0;
    if (memmap_request.response) {
        auto mmap = memmap_request.response;
        for (uint64_t i = 0; i < mmap->entry_count; i++) {
            if (mmap->entries[i]->type == LIMINE_MEMMAP_USABLE)
                total_ram += mmap->entries[i]->length;
        }
    }

    // Sistem bilgileri
    INFO("Framebuffer: %dx%d %dbpp", fb->width, fb->height, fb->bpp);
    INFO("Terminal: %d cols x %d rows", g_terminal->get_cols(), g_terminal->get_rows());
    INFO("Font: %dx%d", font.get_width(), font.get_height());
    INFO("Usable RAM: %d MB", total_ram / (1024 * 1024));
    g_terminal->set_color(Framebuffer::Color(48,214,200), Framebuffer::Color(0,0,0));
    g_terminal->write_line("This operating system project is just for education purpose.");
    g_terminal->write_line("\n\n\n");
    g_terminal->write_line("Desktop is opening..");
    while (1) asm volatile("hlt");
}
