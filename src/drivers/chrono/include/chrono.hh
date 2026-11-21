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

    =========== chrono.hh ===========

    Contains the C++ chrono driver library
    includes implementation of templated members of the `Clock` class as well as some other structures and utilities

    =================================
*/
#ifndef CHRONO_HH
#define CHRONO_HH

#include "chrono.h"
#include "../../../core/isrs/handlers/include/pit.hh"
#include "../../../utils/math.hh"

namespace kaos {
    namespace drivers {
        namespace chrono {
            // define different time units
            using nano = uint64_t;

            /**
             * all different time units that can be used with the chrono library
             */
            enum class unit {
                ns,
                us,
                ms,
                s
            };

            /**
             * utility that returns the multiplier for a given unit
             * @param u the unit to get the multiplier for (unit::ns, ...)
             * @returns the multiplier for the given unit
             */
            constexpr uint32_t mul(unit u) {
                switch(u) {
                    case unit::ns: return 1;
                    case unit::us: return 1'000;
                    case unit::ms: return 1'000'000;
                    case unit::s: return 1'000'000'000;
                }
                return 1; // default to ns
            }

            /**
             * all backends the clock can use to get time [using which methods]
             */
            enum class Backend {
                PIT
            };

            /**
             * the `Clock` class is a wrapper for different backends to be able to interact through a standardized interface
             * @tparam backend The backend to use for the clock (Backend::PIT, Backend::TSC, ...)
             * @note the default backend is `Backend::PIT`
             * @note It is recommended you use, when available, `Backend::TSC` and `Backend::HPET` for better precision. For now, however, only `Backend::PIT` is implemented.
             */
            template<Backend backend = Backend::PIT>
            class Clock {
                public:
                    Clock() = default;
                    ~Clock() = default;

                    /**
                     * returns the current time in ticks since the PIT was initialized
                     * @note this is a wrapper for `pit::get_ticks()`
                     * @note if you want an actual proper timestamp, you should use `chrono::Clock<chrono::Backend::TSC>::now()`
                     */
                    uint64_t now() {
                        if constexpr (backend == Backend::PIT) {
                            return pit::get_ticks();
                        } else {
                            // no other backends for now
                        }
                    };

                    /**
                     * sleeps for the specified duration
                     * @tparam U the time unit
                     * @param duration the duration to sleep
                     */
                    template<unit U = unit::ns>
                    void sleep(uint64_t duration) {
                        if constexpr(backend == Backend::PIT) {
                            // convert duration to ticks
                            uint64_t duration_in_ns = duration * mul(U);

                            // tick to ns
                            uint64_t tick_to_ns = 1'000'000'000ULL / static_cast<uint64_t>(PIT_FREQ);

                            // calculate the number of ticks to wait for (rounded up)
                            const uint64_t ticks = utils::math::div64(duration_in_ns + tick_to_ns - 1, tick_to_ns);

                            // get the current time in ticks
                            uint64_t start = now();

                            // calculate the end time in ticks
                            uint64_t end = start + ticks;

                            // wait until the current time is greater than or equal to the end time
                            while(now() < end) {
                                // for now, busy wait
                            }
                        } else {
                            // no other backends for now
                        }
                    }

                    // utility wrappers for different time units without template shenanigans

                    void sleep_s(uint64_t duration) {
                        sleep<unit::s>(duration); 
                    }

                    void sleep_ms(uint64_t duration) {
                        sleep<unit::ms>(duration); 
                    }

                    void sleep_us(uint64_t duration) {
                        sleep<unit::us>(duration); 
                    }

                    void sleep_ns(uint64_t duration) {
                        sleep<unit::ns>(duration); 
                    }
            };
        }
    }
}

#endif