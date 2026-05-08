#include "timer.hpp"
#include "mmu.hpp"

static const int THRESHOLDS[4] = {1024, 16, 64, 256};

void Timer::initialize() {
    internalCounter = 0xABCC;
    div  = internalCounter >> 8;
    tima = 0;
    tma  = 0;
    tac  = 0xF8;
}

void Timer::step(int tCycles, MMU& mmu) {
    for (int i = 0; i < tCycles; ++i) {
        ++internalCounter;
        div = internalCounter >> 8;

        if (tac & 0x04) {
            int threshold = THRESHOLDS[tac & 0x03];
            int bit = (internalCounter & (threshold - 1)) == 0;
            if (lastBit && !bit) {
                if (++tima == 0) {
                    tima = tma;
                    mmu.requestInterrupt(INT_TIMER);
                }
            }
            lastBit = bit;
        }
    }
}
