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
#include "include/kmain.h"

// (certain functions are assembly functions from libc/src) from rand.s
extern uint32_t rand(uint32_t max, _Bool cpuid_available); 

/**
 * for bootup screen
 */
typedef struct star {
    int x;
    int y;
    int size;
    _Bool going_up;
} star_t;

/**
 * fixed lifetime issues with IDT, GDT, ... by making them static
 */
static tss_entry_t tss = {.ss0=0x10, .esp0=0x90000, .iomap_base=sizeof(tss_entry_t)};
static uint64_t gdt[6];
static uint64_t idt[256];
static idtr_t idtr;

void kmain() {
    // draw line
    vesa_info_t* vesa_info = VESA_INFO;
    volatile unsigned int* screen = (volatile unsigned int*)vesa_info->addr;

    // initialize serial port for debugging
    serial_init();

    // setup GDT and tss
    setup_gdt(gdt, &tss);

    // remap PIC
    remap_pic();

    // setup IDT
    idtr.limit = sizeof(idt) - 1;
    idtr.base = (uint32_t)idt;
    setup_idt(idt, &idtr);

    // initialize PIT
    pit_init();

    // initialize PMM
    pmm_init();

    // initialize VMM
    uint32_t kpd = vmm_init();
    address_space_t kernel_as = { .page_directory = (uint32_t*)(kpd) };
    vmm_identity_map((uint32_t)screen, (uint32_t)screen + vesa_info->pitch * vesa_info->height, P | W | PCD);
    vmm_flush_tlb((uint32_t)screen, &kernel_as);
    vmm_enable_paging();

    // initialize kernel heap
    kheap_init(&kernel_as);

    // enable interrupts
    __asm__ volatile("sti");

    // all stars on the screen
    const int amt = 70;
    star_t stars[amt];
    _Bool cpuid_available = *CPUID_AVAILABLE;

    for(int i = 0; i < amt; i++) {
        // get the random position and size of the star
        int rand_x = rand(vesa_info->width, cpuid_available);
        int rand_y = rand(vesa_info->height, cpuid_available);
        int rand_size = rand(3, cpuid_available) + 1;
        int rand_opacity = rand(255, cpuid_available) + 1;

        // draw the star
        for(int y = 0; y < rand_size; y++) {
            for(int x = 0; x < rand_size; x++) {
                if(rand_x + x < vesa_info->width && rand_y + y < vesa_info->height) {
                    const int index = (rand_y + y) * (vesa_info->pitch / 4) + (rand_x + x);
                    int color = rand_opacity << 24 | 0xFFFFFF;
                    screen[index] = color;
                }
            }
        }

        // save the star's position and size
        stars[i].size = rand_size;
        stars[i].x = rand_x;
        stars[i].y = rand_y;
        stars[i].going_up = rand(2, cpuid_available) == 0 ? true : false;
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
                    if(stars[i].y > 0) stars[i].going_up = rand(2, cpuid_available) == 0 ? true : false;
                } else {
                    if(stars[i].y < vesa_info->height - 1) stars[i].going_up = rand(2, cpuid_available) == 0 ? true : false;
                }
            }
        }

        // every 3 frames, move the stars
        for(int i = 0; i < amt; i++) {
            // erase the star
            for(int y = 0; y < stars[i].size; y++) {
                for(int x = 0; x < stars[i].size; x++) {
                    if(stars[i].x + x < vesa_info->width && stars[i].y + y < vesa_info->height) {
                        const int index = (stars[i].y + y) * (vesa_info->pitch / 4) + (stars[i].x + x);
                        screen[index] = 0x000000;
                    }
                }
            }

            // update position based on direction
            if(stars[i].going_up) {
                if(stars[i].y > 0) stars[i].y--;
                else {
                    stars[i].going_up = false;
                    if(stars[i].y < vesa_info->height - 1) stars[i].y++;
                }
            } else {
                if(stars[i].y < vesa_info->height - 1) stars[i].y++;
                else {
                    stars[i].going_up = true;
                    if(stars[i].y > 0) stars[i].y--;
                }
            }

            // redraw
            const int new_rand_opacity = rand(255, cpuid_available) + 1;

            for(int y = 0; y < stars[i].size; y++) {
                for(int x = 0; x < stars[i].size; x++) {
                    if(stars[i].x + x < vesa_info->width && stars[i].y + y < vesa_info->height) {
                        const int index = (stars[i].y + y) * (vesa_info->pitch / 4) + (stars[i].x + x);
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