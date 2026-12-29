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
#include "include/init.hh"

using namespace kaos;
using namespace kaos::core;

// set IDT, GDT, ... to be static to avoid lifetime issues
static tss_entry_t tss = {.esp0=0x90000, .ss0=0x10, .iomap_base=sizeof(tss_entry_t)};
static uint64_t gdt[6];
static uint64_t idt[256];
static idtr_t idtr;

/**
 * executes initial early setup, like the GDT, IDT, PIC, and serial port initialization
 */
void core::init() {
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
    drivers::pit::init();
}