#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

/*
* Frame buffer is a crusial part of this project. It is used for wiriting or
  painting any pixel of that you want. Assume there is a memory space 
  which is connected to GPU card directly. (Assume 0xFD000000 etc is painting
  to Graphic card) 
  Actually Graphic Card vendors is mapping graphic cards memory map to a common
  memory map space ( Memory Mapped IO / MMIO). Once you write to this adress and 
  this is written to GPU's VRAM. 
  Let me give an example:
  Address : 0xFD000000 + (y * width + x) * 4    -> if you write 0x00FF0000 you will
  see red dot in that pixel. It is 32Bit color and like 0xAlphaRedGreedBlue

  Limine bootloader is taking GPU as linear framebuffer mode and tells to you
  "Framebuffer adress is ...... and widht is ..... and heigth is ......"
  If you write that pixel it works. 
  There is no friver or syscall. Direct memory wiriting operation.

  Normally I planned to make Framebuffer only but after some test I saw that 
  screen tearing. So I planned to implement doublebufferedframebuffer.
  It works like once you write back framebuffer and finished you need to swap 
  it. Than it will show. So you can write next frame at back buffer again. 
*/

class Framebuffer {
public:
    struct Color {
        uint8_t r, g, b, a;
        
        constexpr Color(uint8_t red = 0, uint8_t green = 0, 
                       uint8_t blue = 0, uint8_t alpha = 255)
            : r(red), g(green), b(blue), a(alpha) {}
    };

    Framebuffer() : fb_address_(nullptr), width_(0), height_(0), pitch_(0), bpp_(0), bytes_per_pixel_(0) {}

    Framebuffer(void* fb_address, uint64_t width, uint64_t height,
                uint64_t pitch, uint16_t bpp)
        : fb_address_(static_cast<uint8_t*>(fb_address))
        , width_(width)
        , height_(height)
        , pitch_(pitch)
        , bpp_(bpp)
        , bytes_per_pixel_(bpp / 8)
    {
    }

    void put_pixel(uint64_t x, uint64_t y, Color color) {
        if (x >= width_ || y >= height_) return;
        
        uint8_t* pixel = fb_address_ + y * pitch_ + x * bytes_per_pixel_;
        
        uint32_t* pixel32 = reinterpret_cast<uint32_t*>(pixel);
        *pixel32 = (color.r << 16) | (color.g << 8) | color.b;
    }
    
    void clear(Color color) {

        uint32_t value = (color.r << 16) | (color.g << 8) | color.b;
        uint32_t* fb32 = reinterpret_cast<uint32_t*>(fb_address_);
        
        uint64_t pitch_in_pixels = pitch_ / bytes_per_pixel_;
        
        for (uint64_t y = 0; y < height_; y++) {
            for (uint64_t x = 0; x < width_; x++) {
                fb32[y * pitch_in_pixels + x] = value;
            }
        }
    }
    
    void fill_rect(uint64_t x, uint64_t y, uint64_t w, uint64_t h, Color color) {

        if (x >= width_ || y >= height_) return;
        if (x + w > width_) w = width_ - x;
        if (y + h > height_) h = height_ - y;
        
        uint32_t value = (color.r << 16) | (color.g << 8) | color.b;
        uint32_t* fb32 = reinterpret_cast<uint32_t*>(fb_address_);
        uint64_t pitch_in_pixels = pitch_ / bytes_per_pixel_;
        
        for (uint64_t row = y; row < y + h; row++) {
            for (uint64_t col = x; col < x + w; col++) {
                fb32[row * pitch_in_pixels + col] = value;
            }
        }
    }

    void* get_address() const { return fb_address_; }
    uint64_t get_width() const { return width_; }
    uint64_t get_height() const { return height_; }
    uint64_t get_pitch() const { return pitch_; }
    uint16_t get_bpp() const { return bpp_; }

private:
    uint8_t* fb_address_;
    uint64_t width_;
    uint64_t height_;
    uint64_t pitch_;
    uint16_t bpp_;
    uint8_t bytes_per_pixel_;
};


class DoubleBufferedFramebuffer {
public:
    DoubleBufferedFramebuffer(void* physical_fb_addr, 
                             uint64_t width, uint64_t height,
                             uint64_t pitch, uint16_t bpp) 
        : front_buffer_(physical_fb_addr, width, height, pitch, bpp)
        , width_(width)
        , height_(height)
        , pitch_(pitch)
    {
        // Prepare memory for back buffer.
        buffer_size_ = height * pitch;
        back_buffer_memory_ = new uint8_t[buffer_size_];
        
        // create back buffer
        back_buffer_ = Framebuffer(back_buffer_memory_, width, height, pitch, bpp);
        
        // Install it at beginning
        back_buffer_.clear(Framebuffer::Color(0, 0, 0));
    }
    
    ~DoubleBufferedFramebuffer() {
        delete[] back_buffer_memory_;
    }
    
    Framebuffer& get_back_buffer() {
        return back_buffer_;
    }
    
    const Framebuffer& get_front_buffer() const {
        return front_buffer_;
    }
    
    void swap_buffers() {

        memcpy(front_buffer_.get_address(), 
               back_buffer_.get_address(), 
               buffer_size_);
    }
    
    uint64_t get_width() const { return width_; }
    uint64_t get_height() const { return height_; }

private:
    Framebuffer front_buffer_;
    Framebuffer back_buffer_;
    uint8_t* back_buffer_memory_;
    size_t buffer_size_;
    uint64_t width_;
    uint64_t height_;
    uint64_t pitch_;
};
