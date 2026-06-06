#include <stddef.h>
#include <stdint.h>

static uint8_t heap[16 * 1024 * 1024]; // 16MB
static size_t heap_top = 0;

void* operator new(size_t size) {
    void* ptr = heap + heap_top;
    heap_top += (size + 7) & ~7;
    return ptr;
}

void* operator new[](size_t size) { return operator new(size); }
void operator delete(void*) noexcept {}
void operator delete[](void*) noexcept {}
void operator delete(void*, size_t) noexcept {}
void operator delete[](void*, size_t) noexcept {}
