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
*/
#ifndef KBOOT_INFO
#define KBOOT_INFO

#include<stdint.h>

/* All information gotten from bootloader */

// vesa information gotten from bootloader
typedef struct vesa_info {
    uint16_t pitch;
    uint16_t width;
    uint16_t height;
    uint8_t bpp;
    uint32_t addr;
} __attribute__((packed)) vesa_info_t;

// memory map

typedef enum mmap_type {
    USABLE = 1,
    RESERVED = 2,
    ACPI_TABLES = 3,
    ACPI_NVS = 4,
    BAD_MEMORY = 5
} mmap_type_t;

typedef struct mmap_entry {
    uint64_t base_addr;
    uint64_t length;
    uint32_t type;
} __attribute__((packed)) mmap_entry_t;

// EDID
typedef struct edid {
    uint8_t header[8];
    uint16_t manufacturer_id;
    uint16_t product_code;
    uint32_t serial_number;
    uint8_t week_of_manufacture;
    uint8_t year_of_manufacture;
    uint8_t version;
    uint8_t revision;
    uint8_t video_input_type;               // digital vs analog, bit depth, sync type, etc
    uint8_t horizontal_size_cm;
    uint8_t vertical_size_cm;
    uint8_t display_gamma;                  // gamma = (display_gamma * 100) + 100
    uint8_t feature_support;                // DPMS, standby, suspend, active off, RGB color, preferred timing mode, GTF support
    uint8_t color_characteristics[10];      // point chromaticity coordinates
    uint8_t established_timings[3];         // bitmask for VGA modes
    uint16_t standard_timings[8];           // up to 8 standard resolution/refresh rate pairs
    uint8_t dtds[4][18];                    // 4 detailed timing descriptors
    uint8_t extension_flag;
} __attribute__((packed)) edid_t;

// known address pointers to specific structs (info from bootloader)

// BOOT drive
#define BOOT_DRIVE ((uint8_t*)0x0500) // boot drive pointer

// VESA information pointer
#define VESA_INFO ((vesa_info_t*)0x0510)

// CPUID availability pointer
#define CPUID_AVAILABLE ((uint8_t*)0x0530)

// mmap table pointer

// this is the amount of entries mmap has
#define MMAP_ENTRY_AMT ((uint16_t*)0x0540)
// size of a single entry
#define MMAP_ENTRY_SIZE ((uint32_t*)0x0550)
// table itself
#define MMAP_TABLE ((mmap_entry_t*)0x0560)

// EDID pointer
#define EDID ((edid_t*)0x6900)

// other constants
#define KERNEL_BASE 0x100000                    // 1MB
#define KERNEL_SIZE 0x8000                      // 32KB
#define KERNEL_END (KERNEL_BASE + KERNEL_SIZE)  // kernel base + kernel size
#define MAX_MEM     0x100000000ULL              // 4GB

// utility
static inline mmap_entry_t* mmap_at(uint16_t index) {
    return ((mmap_entry_t*)((uint8_t*)MMAP_TABLE + index * (*MMAP_ENTRY_SIZE)));
}

#endif