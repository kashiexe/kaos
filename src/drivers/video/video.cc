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
#include "include/video.hh"

using namespace kaos;
using namespace kaos::drivers;

void video::init(video::framebuffer* fb) {
    // guard against invalid framebuffers
    if(
        !fb || 
        !fb->addr || 
        fb->width == 0 || 
        fb->height == 0 || 
        fb->pitch == 0 || 
        fb->bpp == 0 || 
        fb->bpp % 8 != 0
    ) {
        // invalid framebuffer
        return;
    }

    
}