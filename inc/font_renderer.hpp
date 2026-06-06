#pragma once
#include "framebuffer.hpp"
#include "psf_font.hpp"



class FontRenderer {
public:
    FontRenderer(DoubleBufferedFramebuffer& display, const PSFFont& font)
        : display_(display), font_(font), fg_color_(255, 255, 255)
        , bg_color_(0, 0, 0)
    {
    }
    
    void set_colors(Framebuffer::Color fg, Framebuffer::Color bg) {
        fg_color_ = fg;
        bg_color_ = bg;
    }
    
    // Arka buffer'a çiz
    void draw_char(uint64_t x, uint64_t y, char c) {
        auto& back_buf = display_.get_back_buffer();
        
        if (c < 0 || c >= static_cast<int>(font_.get_glyph_count())) {
            c = '?';
        }
        
        for (uint32_t row = 0; row < font_.get_height(); row++) {
            for (uint32_t col = 0; col < font_.get_width(); col++) {
                bool pixel_on = font_.get_pixel(c, col, row);
                
                back_buf.put_pixel(
                    x + col,
                    y + row,
                    pixel_on ? fg_color_ : bg_color_
                );
            }
        }
    }
    
    void draw_string(uint64_t x, uint64_t y, const char* str) {
        uint64_t current_x = x;
        
        while (*str) {
            char c = *str++;
            
            if (c == '\n') {
                current_x = x;
                y += font_.get_height();
                continue;
            }
            
            if (c == '\t') {
                current_x += font_.get_width() * 4;
                continue;
            }
            
            if (current_x + font_.get_width() > display_.get_width()) {
                current_x = x;
                y += font_.get_height();
            }
            
            if (y + font_.get_height() > display_.get_height()) {
                break;
            }
            
            draw_char(current_x, y, c);
            current_x += font_.get_width();
        }
    }
    
    uint32_t get_char_width() const { return font_.get_width(); }
    uint32_t get_char_height() const { return font_.get_height(); }
    
private:
    DoubleBufferedFramebuffer& display_;
    const PSFFont& font_;
    Framebuffer::Color fg_color_;
    Framebuffer::Color bg_color_;
};