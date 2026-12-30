// Linked into sim_shaken only. Adds a random number of bytes to every
// allocation, so a run that depends on memory addresses changes every time.
#include <chrono>
#include <cstdlib>
#include <new>
#include <random>

const unsigned int MAX_PADDING_BYTES = 512;

void * operator new(std::size_t size) {
    static std::minstd_rand generator(
        std::chrono::high_resolution_clock::now().time_since_epoch().count()
    );
    void * block = std::malloc(size + 1 + generator() % MAX_PADDING_BYTES);
    if (!block) {
        throw std::bad_alloc();
    }
    return block;
}

void operator delete(void * block) noexcept {
    std::free(block);
}

void operator delete(void * block, std::size_t) noexcept {
    std::free(block);
}
