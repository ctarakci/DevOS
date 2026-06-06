// psf_font.hpp
#pragma once
#include <stdint.h>
#include <stddef.h>

// PSF1 Font Header
struct PSF1Header {
    uint8_t magic[2];      // 0x36, 0x04
    uint8_t mode;          // 0 = 256 characters, 1 = 512 characters
    uint8_t char_size;     // character height (generally 8, 12, 16)
};

// PSF2 Font Header (new version)
struct PSF2Header {
    uint8_t magic[4];      // 0x72, 0xb5, 0x4a, 0x86
    uint32_t version;
    uint32_t header_size;
    uint32_t flags;
    uint32_t glyph_count;  // total character count
    uint32_t bytes_per_glyph; // byte count for each character
    uint32_t height;       // height
    uint32_t width;        // width (generally 8)
};

class PSFFont {
public:
    PSFFont() : glyph_data_(nullptr), width_(0), height_(0), 
                glyph_count_(0), bytes_per_glyph_(0) {}
    
    ~PSFFont() {
        // If font is embedded to memory do not delete it
    }
    
    // load embedded font  (binary linked)
    bool load_embedded(const uint8_t* font_data) {
        // PSF2 magic control
        auto* psf2 = reinterpret_cast<const PSF2Header*>(font_data);
        
        if (psf2->magic[0] == 0x72 && psf2->magic[1] == 0xb5 &&
            psf2->magic[2] == 0x4a && psf2->magic[3] == 0x86) {
            
            width_ = psf2->width;
            height_ = psf2->height;
            glyph_count_ = psf2->glyph_count;
            bytes_per_glyph_ = psf2->bytes_per_glyph;
            glyph_data_ = font_data + psf2->header_size;
            
            return true;
        }
        
        // PSF1 control
        auto* psf1 = reinterpret_cast<const PSF1Header*>(font_data);
        if (psf1->magic[0] == 0x36 && psf1->magic[1] == 0x04) {
            width_ = 8; // PSF1 always 8 pixel widht
            height_ = psf1->char_size;
            glyph_count_ = (psf1->mode == 0) ? 256 : 512;
            bytes_per_glyph_ = height_; 
            
            glyph_data_ = font_data + sizeof(PSF1Header);
            return true;
        }
        
        return false;
    }
    
    // Take bitmap for a character
    const uint8_t* get_glyph(char c) const {
        if (!glyph_data_) return nullptr;
        
        size_t offset = static_cast<size_t>(c) * bytes_per_glyph_;
        if (offset >= glyph_count_ * bytes_per_glyph_) {
            // If there is no character show blank or ?
            offset = 0; // you can write  '?' as well. I choose blank with 0
        }
        
        return glyph_data_ + offset;
    }
    
    bool get_pixel(char c, uint32_t x, uint32_t y) const {
        if (x >= width_ || y >= height_) return false;
        
        const uint8_t* glyph = get_glyph(c);
        if (!glyph) return false;
        
        uint32_t byte_offset = y * ((width_ + 7) / 8) + (x / 8);
        uint32_t bit_offset = 7 - (x % 8); // MSB first
        
        return (glyph[byte_offset] >> bit_offset) & 1;
    }
    
    uint32_t get_width() const { return width_; }
    uint32_t get_height() const { return height_; }
    uint32_t get_glyph_count() const { return glyph_count_; }
    
private:
    const uint8_t* glyph_data_;
    uint32_t width_;
    uint32_t height_;
    uint32_t glyph_count_;
    uint32_t bytes_per_glyph_;
};