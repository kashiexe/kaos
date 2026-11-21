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

    ========== chrono ===========

    Contains the implementation of non-templated functions for the chrono driver as well as utilities and the extern C wrappers

    =============================
*/
#include "include/chrono.hh"

using namespace kaos;
using namespace kaos::drivers;
using namespace kaos::drivers::chrono;

extern "C" {
    void sleep_ms(uint64_t duration) {
        Clock<Backend::PIT> clock;
        clock.sleep_ms(duration);
    }
}