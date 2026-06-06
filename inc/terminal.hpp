#pragma once
#include "framebuffer.hpp"
#include "psf_font.hpp"
#include "font_renderer.hpp"
#include <string.h>
#include <stdarg.h>

class Terminal {
public:
    Terminal(DoubleBufferedFramebuffer& display, PSFFont& font)
        : display_(display)
        , font_(font)
        , renderer_(display, font)
        , cursor_x_(0)
        , cursor_y_(0)
        , cursor_visible_(true)
        , dirty_(true)
    {
        cols_ = display.get_width() / font.get_width();
        rows_ = display.get_height() / font.get_height();
        
        terminal_buffer_ = new TerminalCell[cols_ * rows_];
        clear();
    }
    
    ~Terminal() {
        delete[] terminal_buffer_;
    }
    
    void clear() {
        for (uint32_t i = 0; i < cols_ * rows_; i++) {
            terminal_buffer_[i].character = ' ';
            terminal_buffer_[i].fg = Framebuffer::Color(255, 255, 255);
            terminal_buffer_[i].bg = Framebuffer::Color(0, 0, 0);
            terminal_buffer_[i].dirty = true;
        }
        cursor_x_ = 0;
        cursor_y_ = 0;
        dirty_ = true;
    }
    
    void put_char(char c) {
        switch (c) {
            case '\n':
                new_line();
                break;
                
            case '\r':
                cursor_x_ = 0;
                dirty_ = true;
                break;
                
            case '\t':
                cursor_x_ = (cursor_x_ + 4) & ~3;
                if (cursor_x_ >= cols_) {
                    new_line();
                }
                dirty_ = true;
                break;
                
            case '\b':
                if (cursor_x_ > 0) {
                    cursor_x_--;
                    auto& cell = get_cell(cursor_x_, cursor_y_);
                    cell.character = ' ';
                    cell.dirty = true;
                    dirty_ = true;
                }
                break;
                
            default:
                if (cursor_x_ >= cols_) {
                    new_line();
                }
                
                auto& cell = get_cell(cursor_x_, cursor_y_);
                cell.character = c;
                cell.fg = current_fg_;
                cell.bg = current_bg_;
                cell.dirty = true;
                
                cursor_x_++;
                dirty_ = true;
                break;
        }
    }
    
    void write(const char* str) {
        while (*str) {
            put_char(*str++);
        }
        if (dirty_) {
            render();
            display_.swap_buffers();
        }
    }
    
    void write_line(const char* str) {
        write(str);
        put_char('\n');
        if (dirty_) {
            render();
            display_.swap_buffers();
        }
    }
    
    void printf(const char* format, ...) {
        char buffer[512];
        
        va_list args;
        va_start(args, format);
        
        char* buf_ptr = buffer;
        const char* fmt_ptr = format;
        
        while (*fmt_ptr && (buf_ptr - buffer) < 511) {
            if (*fmt_ptr == '%') {
                fmt_ptr++;
                switch (*fmt_ptr) {
                    case 'd': {
                        int val = va_arg(args, int);
                        buf_ptr += int_to_str(val, buf_ptr, 10);
                        break;
                    }
                    case 'u': {
                        unsigned int val = va_arg(args, unsigned int);
                        buf_ptr += int_to_str(val, buf_ptr, 10);
                        break;
                    }
                    case 'x': {
                        unsigned int val = va_arg(args, unsigned int);
                        buf_ptr += int_to_str(val, buf_ptr, 16);
                        break;
                    }
                    case 'p': {
                        void* ptr = va_arg(args, void*);
                        buf_ptr += int_to_str((uint64_t)ptr, buf_ptr, 16);
                        break;
                    }
                    case 's': {
                        const char* s = va_arg(args, const char*);
                        while (*s && (buf_ptr - buffer) < 511) {
                            *buf_ptr++ = *s++;
                        }
                        break;
                    }
                    case 'c': {
                        *buf_ptr++ = (char)va_arg(args, int);
                        break;
                    }
                }
                fmt_ptr++;
            } else {
                *buf_ptr++ = *fmt_ptr++;
            }
        }
        
        *buf_ptr = '\0';
        va_end(args);
        
        write(buffer);
    }
    
    void set_color(Framebuffer::Color fg, Framebuffer::Color bg) {
        current_fg_ = fg;
        current_bg_ = bg;
    }
    
    void update() {
        if (dirty_) {
            render();
            display_.swap_buffers();
            dirty_ = false;
        }
    }
    
    void force_render() {
        render();
        display_.swap_buffers();
        dirty_ = false;
    }
    
    uint32_t get_cols() const { return cols_; }
    uint32_t get_rows() const { return rows_; }
    
private:
    struct TerminalCell {
        char character;
        Framebuffer::Color fg;
        Framebuffer::Color bg;
        bool dirty;  
        
        TerminalCell() : character(' '), dirty(true) {}
    };
    
    DoubleBufferedFramebuffer& display_;
    PSFFont& font_;
    FontRenderer renderer_;
    
    uint32_t cols_;
    uint32_t rows_;
    uint32_t cursor_x_;
    uint32_t cursor_y_;
    bool cursor_visible_;
    bool dirty_;
    
    TerminalCell* terminal_buffer_;
    Framebuffer::Color current_fg_{255, 255, 255};
    Framebuffer::Color current_bg_{0, 0, 0};
    
    TerminalCell& get_cell(uint32_t x, uint32_t y) {
        return terminal_buffer_[y * cols_ + x];
    }
    
    void new_line() {
        cursor_x_ = 0;
        cursor_y_++;
        
        if (cursor_y_ >= rows_) {
            scroll_up(1);
        } else {
            dirty_ = true;
        }
    }
    
    void scroll_up(uint32_t lines) {
        memmove(terminal_buffer_, 
                terminal_buffer_ + lines * cols_,
                (rows_ - lines) * cols_ * sizeof(TerminalCell));
        
        for (uint32_t i = (rows_ - lines) * cols_; i < rows_ * cols_; i++) {
            terminal_buffer_[i].character = ' ';
            terminal_buffer_[i].fg = current_fg_;
            terminal_buffer_[i].bg = current_bg_;
            terminal_buffer_[i].dirty = true;
        }
        
        cursor_y_ -= lines;
        dirty_ = true;
    }
    
    void render() {
        auto& back_buf = display_.get_back_buffer();
        
        for (uint32_t row = 0; row < rows_; row++) {
            for (uint32_t col = 0; col < cols_; col++) {
                auto& cell = terminal_buffer_[row * cols_ + col];
                
                if (!cell.dirty && !dirty_) continue; 
                
                uint64_t x = col * font_.get_width();
                uint64_t y = row * font_.get_height();
                
                back_buf.fill_rect(x, y, 
                                 font_.get_width(), font_.get_height(), 
                                 cell.bg);
                
                if (cell.character != ' ') {
                    renderer_.set_colors(cell.fg, cell.bg);
                    renderer_.draw_char(x, y, cell.character);
                }
                
                cell.dirty = false;
            }
        }
        
        if (cursor_visible_) {
            draw_cursor();
        }
        
        for (uint32_t i = 0; i < cols_ * rows_; i++) {
            terminal_buffer_[i].dirty = false;
        }
    }
    
    void draw_cursor() {
        auto& back_buf = display_.get_back_buffer();
        
        uint64_t x = cursor_x_ * font_.get_width();
        uint64_t y = cursor_y_ * font_.get_height();
        
        back_buf.fill_rect(x, y + font_.get_height() - 2,
                          font_.get_width(), 2,
                          Framebuffer::Color(255, 255, 255));
    }
    
    static int int_to_str(unsigned long value, char* buffer, int base) {
        const char digits[] = "0123456789ABCDEF";
        char temp[64];
        int i = 0;
        
        if (value == 0) {
            buffer[0] = '0';
            return 1;
        }
        
        while (value > 0) {
            temp[i++] = digits[value % base];
            value /= base;
        }
        
        int count = 0;
        while (i > 0) {
            buffer[count++] = temp[--i];
        }
        
        return count;
    }
};