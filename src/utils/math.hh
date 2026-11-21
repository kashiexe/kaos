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

    =========== math.hh ===========

    Contains the definitions for the math utility functions

    ===============================
*/
#ifndef MATH_HH
#define MATH_HH

#include "math.h"

namespace kaos {
    namespace utils {
        namespace math {
            uint64_t div64(uint64_t num, uint64_t den, uint64_t* rem = nullptr);
        }
    }
}

#endif