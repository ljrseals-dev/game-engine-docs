#include "engine/core/allocator.hpp"
#include <cassert>
#include <iostream>
#include <cstdint>

using namespace engine::core;

void test_linear() {
    LinearAllocator arena(1024);
    void* a = arena.allocate(64, 16);
    void* b = arena.allocate(128, 32);
    assert(a != nullptr && b != nullptr);
    assert(reinterpret_cast<std::uintptr_t>(a) % 16 == 0);
    assert(reinterpret_cast<std::uintptr_t>(b) % 32 == 0);
    assert(arena.used() >= 64 + 128);
    arena.reset();
    assert(arena.used() == 0);
    std::cout << "  LinearAllocator OK\n";
}

void test_pool() {
    struct Foo { int x; float y; };
    PoolAllocator<Foo, 8> pool;
    Foo* p0 = pool.create(1, 2.f);
    Foo* p1 = pool.create(3, 4.f);
    assert(p0 && p1);
    assert(p0->x == 1 && p1->x == 3);
    pool.destroy(p0);
    Foo* p2 = pool.create(5, 6.f);
    assert(p2); // should reuse
    std::cout << "  PoolAllocator OK\n";
}

int main() {
    std::cout << "Allocator tests:\n";
    test_linear();
    test_pool();
    std::cout << "All allocator tests passed.\n";
    return 0;
}
