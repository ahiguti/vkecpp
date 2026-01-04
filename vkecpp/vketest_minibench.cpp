
#include <vkecpp/vketest_minibench.hpp>
#include <cstdint>
#include <chrono>

#define INLINE_FUNC

namespace {

uint32_t rand_seed = 0;

void init_short(uint32_t seed)
{
  rand_seed = seed;
}

uint32_t generate()
{
  rand_seed = 1103515245u * rand_seed + 12345u;
  return rand_seed;
}

void setup() {
  #ifdef ARDUINO
  Serial.begin(9600);
  while (!Serial) { }
  delay(3000);
  #endif
}

double minibench_loop(uint64_t loop_max)
{
  auto t0 = std::chrono::system_clock::now();
  init_short(12345u);
  for (uint64_t i = 0u; i < loop_max; ++i) {
    #ifdef INLINE_FUNC
    rand_seed = 1103515245u * rand_seed + 12345u;
    #else
    generate();
    #endif
  }
  uint32_t v = generate();
  #ifdef ARDUINO
  unsigned long t1 = millis();
  Serial.print((uint32_t)loop_max);
  Serial.print(" ");
  Serial.print(v, HEX);
  Serial.print(" ");
  Serial.print(t1 - t0);
  Serial.println("");
  #else
  auto t1 = std::chrono::system_clock::now();
  auto tdiff = (unsigned long long)
    std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
  fprintf(stderr, "%llu %x %llu\n", (unsigned long long)loop_max, (unsigned)v,
    tdiff);
  #endif
  return (double)tdiff / 1000.0;
}

} // namespace

double vketest_minibench()
{
  uint64_t loop_max = 1;
  setup();
  while (true) {
    loop_max *= 10u;
    double tdiff = minibench_loop(loop_max);
    if (tdiff > 1.0) {
      return double(loop_max) / tdiff;
    }
  }
}

#if 0

Arduino Leonardo ATmega32U4 16MHz
10000 C93D282E 103
100000 E0C5E35E 1030
1000000 241073E 10302

Arduino Due Cortex-M3 84MHz
10000 C93D282E 5
100000 E0C5E35E 59
1000000 241073E 596
10000000 F1533DFE 5959
(インライン展開)
10000 C93D282E 2
100000 E0C5E35E 25
1000000 241073E 250
10000000 F1533DFE 2503
100000000 71C2A17E 25031

Arduino UNO R4 Cortex-M4 48MHz
10000 C93D282E 5
100000 E0C5E35E 50
1000000 241073E 502
10000000 F1533DFE 5014
100000000 71C2A17E 50140

Spresense Cortex-M4F 156MHz
10000 C93D282E 2
100000 E0C5E35E 22
1000000 241073E 218
10000000 F1533DFE 2180
100000000 71C2A17E 21800
1000000000 2B79847E 218009
(インライン展開)
10000 C93D282E 1
100000 E0C5E35E 7
1000000 241073E 71
10000000 F1533DFE 705
100000000 71C2A17E 7053
1000000000 2B79847E 70533

Raspberry Pi Pico 133MHz
10000 C93D282E 3
100000 E0C5E35E 25
1000000 241073E 244
10000000 F1533DFE 2440
100000000 71C2A17E 24402
(インライン展開)
10000 C93D282E 1
100000 E0C5E35E 11
1000000 241073E 114
10000000 F1533DFE 1141
100000000 71C2A17E 11404
1000000000 2B79847E 114039

ESP32-WROOM-32E 240MHz?
10000 C93D282E 2
100000 E0C5E35E 18
1000000 241073E 185
10000000 F1533DFE 1845
100000000 71C2A17E 18450
(インライン展開)
10000 C93D282E 1
100000 E0C5E35E 9
1000000 241073E 92
10000000 F1533DFE 923
100000000 71C2A17E 9225

MSP430FR5994 16MHz
10000 C93D282E 58
100000 E0C5E35E 553
1000000 241073E 5388
10000000 F1533DFE 53825

MSP430G2553 16MHz
10000 C93D282E 271
100000 E0C5E35E 2686
1000000 241073E 26719

microblaze 83MHz dram+cache
10000 C93D282E 5
100000 E0C5E35E 57
1000000 241073E 564
10000000 F1533DFE 5640
100000000 71C2A17E 56400

microblaze 83MHz MUL32 dram+cache
10000 C93D282E 1
100000 E0C5E35E 13
1000000 241073E 132
10000000 F1533DFE 1320
100000000 71C2A17E 13200

Zynq Cortex-A9 667MHz
10000 C93D282E 0
100000 E0C5E35E 1
1000000 241073E 7
10000000 F1533DFE 70
100000000 71C2A17E 700

ZynqMP Cortex-A53 1.3GHz
10000 c93d282e 0
100000 e0c5e35e 0
1000000 241073e 2
10000000 f1533dfe 22
100000000 71c2a17e 225
1000000000 2b79847e 2254

Core-i7 11700F 4.9GHz
10000 c93d282e 0
100000 e0c5e35e 0
1000000 241073e 2
10000000 f1533dfe 8
100000000 71c2a17e 89
1000000000 2b79847e 855
10000000000 6cf2627e 8575

#endif
