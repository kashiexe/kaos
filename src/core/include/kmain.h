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
#ifndef KMAIN
#define KMAIN

// std includes
#include<stdint.h>

// local includes
#include "gdt.h"
#include "idt.h"
#include "boot_info.h"
#include "pic.h"
#include "serial.h"
#include "../../mm/include/pmm.h"
#include "../../mm/include/vmm.h"
#include "../../mm/include/kheap.h"
#include "../isrs/handlers/include/pit.h"
#include "../../drivers/chrono/include/chrono.h"

#endif