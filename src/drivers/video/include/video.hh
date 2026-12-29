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
#ifndef VIDEO_HH
#define VIDEO_HH

// std includes
#include<stddef.h>

// local includes
#include "video.h"

namespace kaos {
    namespace drivers {
        namespace video {
            struct framebuffer {
                uint32_t* addr;
                uint32_t width;
                uint32_t height;
                uint32_t pitch;
                uint32_t bpp;
            };

            // represents a rectangle (or area) on the screen
            struct rect {
                uint32_t x;
                uint32_t y;
                uint32_t width;
                uint32_t height;
            };

            // framebuffer state
            struct fb_state {
                framebuffer info{};
                uint8_t* lfb = nullptr;
                uint8_t* backbuffer = nullptr;
                uint32_t bpp = 0;

                // dirty rect tracking
                static constexpr size_t max_dirty = 64;
                rect dirty_rects[max_dirty]{};
                size_t num_dirty = 0;
                bool dirty = false;
            };

            void init(framebuffer* fb);

            void put_pixel(uint32_t x, uint32_t y, uint32_t color);
            void fill_rect(uint32_t x, uint32_t y, uint32_t width, uint32_t height, uint32_t color);
        }
    }
}

#endif