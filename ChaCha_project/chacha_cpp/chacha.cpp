#include "pch.h"
#include <cstddef>
#include <cstdint>

namespace {

uint32_t rotl32(uint32_t x, int n) {
    return (x << n) | (x >> (32 - n));
}

void quarter_round(uint32_t& a, uint32_t& b, uint32_t& c, uint32_t& d) {
    a += b; d ^= a; d = rotl32(d, 16);
    c += d; b ^= c; b = rotl32(b, 12);
    a += b; d ^= a; d = rotl32(d, 8);
    c += d; b ^= c; b = rotl32(b, 7);
}

size_t slot(int block, int i) {
    return (i / 4) * 8 + block * 4 + (i % 4);
}

}

extern "C" __declspec(dllexport)
void chacha20_blocks(uint32_t* states, size_t pairs) {
    for (size_t p = 0; p < pairs; ++p) {
        uint32_t* pair = states + 32 * p;

        for (int block = 0; block < 2; ++block) {
            uint32_t x[16];
            for (int i = 0; i < 16; ++i) {
                x[i] = pair[slot(block, i)];
            }

            for (int round = 0; round < 10; ++round) {
                quarter_round(x[0], x[4], x[8],  x[12]);
                quarter_round(x[1], x[5], x[9],  x[13]);
                quarter_round(x[2], x[6], x[10], x[14]);
                quarter_round(x[3], x[7], x[11], x[15]);
                quarter_round(x[0], x[5], x[10], x[15]);
                quarter_round(x[1], x[6], x[11], x[12]);
                quarter_round(x[2], x[7], x[8],  x[13]);
                quarter_round(x[3], x[4], x[9],  x[14]);
            }

            for (int i = 0; i < 16; ++i) {
                pair[slot(block, i)] += x[i];
            }
        }
    }
}
