/*
    Copyright 2026 Kashi

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.

    =========== kheap.h =========

    C definitions for kheap.hh

    =============================
*/
#ifndef KHEAP_H
#define KHEAP_H

#include<stdint.h>

#include "vmm.h"

#define KHEAP_START 0xC0000000

#ifdef __cplusplus
extern "C" {
#endif
    typedef struct kheap_block {
        uint32_t size;              // total block size (including header)
        struct kheap_block* next;   // next block in heap
        struct kheap_block* prev;   // coalescing
        bool free;                  // whether this block is free
    } kheap_block_t;

    void kheap_init(address_space_t* as);
    void* kmalloc(uint32_t size);
    void kfree(void* ptr);
    void* kheap_grow(uint32_t size);
#ifdef __cplusplus
}
#endif

#endif