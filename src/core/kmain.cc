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

    =========== Kernel Main Function ===========

    This is the main function of the kernel. 
    - It coordinates the essential setups
    - It sets up all necessary components
    - Initializes the kernel's main loop (essential for services and tasks)
    among other things.

    ============================================
*/
#include "include/kmain.hh"

extern "C" uint32_t rand(uint32_t max, bool cpuid_available);

using namespace kaos;

/**
 * for bootup screen [temporarily here]
 */
typedef struct star {
    int x;
    int y;
    int size;
    _Bool going_up;
} star_t;

/**
 * entry point to the kernel (all initialization steps)
 */
extern "C" void kmain() {
    // early initialization
    core::init();

    // initialize memory
    pmm::init();

    auto kpd = vmm::init();
    address_space_t kernel_as = { .page_directory = (uint32_t*)(kpd) };
    vmm::identity_map((uint32_t)VESA_INFO->addr, (uint32_t)VESA_INFO->addr + VESA_INFO->pitch * VESA_INFO->height, P | W | PCD);
    vmm::flush_tlb((uint32_t)VESA_INFO->addr, &kernel_as);
    vmm::enable_paging();

    // initialize kernel heap
    core::heap::init(&kernel_as);

    // enable interrupts
    asm volatile("sti");

    // driver setups
    auto fb = static_cast<drivers::video::framebuffer*>(core::heap::kmalloc(sizeof(drivers::video::framebuffer)));
    fb->addr = (uint32_t*)VESA_INFO->addr;
    fb->width = VESA_INFO->width;
    fb->height = VESA_INFO->height;
    fb->pitch = VESA_INFO->pitch;
    fb->bpp = VESA_INFO->bpp;
    drivers::video::init(fb);

    // draw starfield

    // all stars on the screen
    volatile unsigned int* screen = (volatile unsigned int*)VESA_INFO->addr;
    const int amt = 70;
    star_t stars[amt];
    _Bool cpuid_available = *CPUID_AVAILABLE;

    for(int i = 0; i < amt; i++) {
        // get the random position and size of the star
        int rand_x = rand(VESA_INFO->width, cpuid_available);
        int rand_y = rand(VESA_INFO->height, cpuid_available);
        int rand_size = rand(3, cpuid_available) + 1;
        int rand_opacity = rand(255, cpuid_available) + 1;

        // draw the star
        for(int y = 0; y < rand_size; y++) {
            for(int x = 0; x < rand_size; x++) {
                if(rand_x + x < VESA_INFO->width && rand_y + y < VESA_INFO->height) {
                    const int index = (rand_y + y) * (VESA_INFO->pitch / 4) + (rand_x + x);
                    int color = rand_opacity << 24 | 0xFFFFFF;
                    screen[index] = color;
                }
            }
        }

        // save the star's position and size
        stars[i].size = rand_size;
        stars[i].x = rand_x;
        stars[i].y = rand_y;
        stars[i].going_up = rand(2, cpuid_available) == 0;
    }

    // move stars
    uint32_t frame = 0;
    uint8_t fps = 20;

    while(1) {
        // new direction every 5 frames
        if(frame % 5 == 0) {
            for(int i = 0; i < amt; i++) {
                // move up or down (up if rand is even)
                if(rand(10, cpuid_available) % 2 == 0) {
                    if(stars[i].y > 0) stars[i].going_up = rand(2, cpuid_available) == 0;
                } else {
                    if(stars[i].y < VESA_INFO->height - 1) stars[i].going_up = rand(2, cpuid_available) == 0;
                }
            }
        }

        // every 3 frames, move the stars
        for(int i = 0; i < amt; i++) {
            // erase the star
            for(int y = 0; y < stars[i].size; y++) {
                for(int x = 0; x < stars[i].size; x++) {
                    if(stars[i].x + x < VESA_INFO->width && stars[i].y + y < VESA_INFO->height) {
                        const int index = (stars[i].y + y) * (VESA_INFO->pitch / 4) + (stars[i].x + x);
                        screen[index] = 0x000000;
                    }
                }
            }

            // update position based on direction
            if(stars[i].going_up) {
                if(stars[i].y > 0) stars[i].y--;
                else {
                    stars[i].going_up = false;
                    if(stars[i].y < VESA_INFO->height - 1) stars[i].y++;
                }
            } else {
                if(stars[i].y < VESA_INFO->height - 1) stars[i].y++;
                else {
                    stars[i].going_up = true;
                    if(stars[i].y > 0) stars[i].y--;
                }
            }

            // redraw
            const int new_rand_opacity = rand(255, cpuid_available) + 1;

            for(int y = 0; y < stars[i].size; y++) {
                for(int x = 0; x < stars[i].size; x++) {
                    if(stars[i].x + x < VESA_INFO->width && stars[i].y + y < VESA_INFO->height) {
                        const int index = (stars[i].y + y) * (VESA_INFO->pitch / 4) + (stars[i].x + x);
                        int color = new_rand_opacity << 24 | 0xFFFFFF;
                        screen[index] = color;
                    }
                }
            }
        }

        frame++;
        sleep_ms(1000/fps);
    };
}