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

    =========== math.cc ===========

    Contains the implementation of the math utility functions

    ===============================
*/
#include "math.hh"

using namespace kaos;
using namespace kaos::utils;

/**
 * divides 2 64-bit uints and returns the quotient
 * @param num the numerator
 * @param den the denominator
 * @param rem optional pointer to store the remainder
 * @returns the quotient of num / den
 * @note this function is used since KAOS is 32-bit and doesn't support 64-bit division
 */
uint64_t math::div64(uint64_t num, uint64_t den, uint64_t* rem) {
    // avoid division by zero
    if(den == 0) {
        if(rem) *rem = 0;
        return 0; 
    }

    // initialize quotient and remainder
    uint64_t quotient = 0;
    uint64_t remainder = num;

    // align divisor to the highest bit of the numerator
    uint32_t shift = 0;
    uint64_t d = den;
    while(!(d >> 63) && (d << 1) <= remainder) {
        d <<= 1;
        shift++;
    }

    // restoring division algorithm
    for(int32_t i = static_cast<int32_t>(shift); i >= 0; i--) {
        if(remainder >= d) {
            remainder -= d;
            quotient |= 1ULL << i;
        }
        d >>= 1;
    }

    // set the remainder if possible and return the quotient
    if(rem) *rem = remainder;
    return quotient;
}

extern "C" {
    uint64_t umath_div64(uint64_t num, uint64_t den, uint64_t* rem) {
        return math::div64(num, den, rem);
    }
}