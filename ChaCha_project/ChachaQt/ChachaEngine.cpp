#include "ChachaEngine.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <intrin.h>

#include <algorithm>
#include <chrono>
#include <cstring>
#include <fstream>
#include <functional>
#include <thread>

namespace engine {

int logicalProcessorCount() {
    DWORD count = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
    if (count == 0) {
        count = std::thread::hardware_concurrency();
    }
    return std::clamp(static_cast<int>(count), kMinThreads, kMaxThreads);
}

bool cpuHasAvx2() {
    int regs[4] = {};
    __cpuid(regs, 0);
    const int maxLeaf = regs[0];
    if (maxLeaf < 7) {
        return false;
    }

    __cpuid(regs, 1);
    const bool osxsave = (regs[2] & (1 << 27)) != 0;
    const bool avx     = (regs[2] & (1 << 28)) != 0;
    if (!osxsave || !avx) {
        return false;
    }
    const unsigned long long xcr0 = _xgetbv(0);
    if ((xcr0 & 0x6) != 0x6) {
        return false;
    }

    __cpuidex(regs, 7, 0);
    return (regs[1] & (1 << 5)) != 0;
}

std::string cpuName() {
    int regs[4] = {};
    __cpuid(regs, static_cast<int>(0x80000000));
    if (static_cast<unsigned>(regs[0]) < 0x80000004u) {
        return "unknown CPU";
    }
    char brand[49] = {};
    for (int i = 0; i < 3; ++i) {
        __cpuid(regs, static_cast<int>(0x80000002u + i));
        std::memcpy(brand + 16 * i, regs, 16);
    }
    std::string name(brand);
    const size_t first = name.find_first_not_of(' ');
    const size_t last = name.find_last_not_of(' ');
    return first == std::string::npos ? std::string("unknown CPU") : name.substr(first, last - first + 1);
}

namespace {

const size_t kPairsPerCall = 32;
const size_t kBlocksPerCall = 2 * kPairsPerCall;

uint32_t load32_le(const uint8_t* p) {
    return  static_cast<uint32_t>(p[0])
         | (static_cast<uint32_t>(p[1]) << 8)
         | (static_cast<uint32_t>(p[2]) << 16)
         | (static_cast<uint32_t>(p[3]) << 24);
}

void initialState(uint32_t state[16], const ChachaParams& params) {
    state[0] = 0x61707865u;
    state[1] = 0x3320646eu;
    state[2] = 0x79622d32u;
    state[3] = 0x6b206574u;
    for (int i = 0; i < 8; ++i) {
        state[4 + i] = load32_le(params.key + 4 * i);
    }
    state[12] = 0;
    for (int i = 0; i < 3; ++i) {
        state[13 + i] = load32_le(params.nonce + 4 * i);
    }
}

uint32_t* blockInPairs(uint32_t* pairs, size_t b) {
    return pairs + (b / 2) * 32 + (b % 2) * 4;
}

void xorChunk(ChachaFn fn, const uint8_t* in, uint8_t* out, size_t len,
              const ChachaParams& params, uint32_t counter) {
    uint32_t base[16];
    initialState(base, params);
    alignas(32) uint32_t pairs[kPairsPerCall * 32];

    while (len > 0) {
        const size_t bytes = std::min(len, kBlocksPerCall * kBlockSize);
        const size_t blocks = (bytes + kBlockSize - 1) / kBlockSize;
        const size_t pairCount = (blocks + 1) / 2;

        for (size_t b = 0; b < 2 * pairCount; ++b) {
            base[12] = counter + static_cast<uint32_t>(b);
            uint32_t* dst = blockInPairs(pairs, b);
            for (int row = 0; row < 4; ++row) {
                std::memcpy(dst + row * 8, base + row * 4, 16);
            }
        }

        fn(pairs, pairCount);

        for (size_t b = 0; b < blocks; ++b) {
            const uint32_t* ks = blockInPairs(pairs, b);
            for (int row = 0; row < 4; ++row) {
                const size_t offset = b * kBlockSize + row * 16;
                if (offset >= bytes) {
                    break;
                }
                const uint8_t* key = reinterpret_cast<const uint8_t*>(ks + row * 8);
                if (bytes - offset >= 16) {
                    uint64_t d[2], k[2];
                    std::memcpy(d, in + offset, 16);
                    std::memcpy(k, key, 16);
                    d[0] ^= k[0];
                    d[1] ^= k[1];
                    std::memcpy(out + offset, d, 16);
                } else {
                    for (size_t i = 0; offset + i < bytes; ++i) {
                        out[offset + i] = static_cast<uint8_t>(in[offset + i] ^ key[i]);
                    }
                }
            }
        }

        in += bytes;
        out += bytes;
        len -= bytes;
        counter += static_cast<uint32_t>(blocks);
    }
}

}

long long processParallel(ChachaFn fn, const uint8_t* in, uint8_t* out, size_t len,
                          const ChachaParams& params, int threads, int* usedThreads) {
    if (usedThreads) {
        *usedThreads = 0;
    }
    if (fn == nullptr || len == 0) {
        return 0;
    }

    threads = std::clamp(threads, kMinThreads, kMaxThreads);
    const size_t totalBlocks = (len + kBlockSize - 1) / kBlockSize;
    const size_t threadCount = std::min(static_cast<size_t>(threads), totalBlocks);
    const size_t blocksPerThread = totalBlocks / threadCount;
    const size_t extraBlocks = totalBlocks % threadCount;

    std::vector<std::thread> pool;
    pool.reserve(threadCount);

    const auto start = std::chrono::steady_clock::now();
    try {
        size_t firstBlock = 0;
        for (size_t i = 0; i < threadCount; ++i) {
            const size_t blocks = blocksPerThread + (i < extraBlocks ? 1 : 0);
            const size_t offset = firstBlock * kBlockSize;
            const size_t end = std::min(len, (firstBlock + blocks) * kBlockSize);
            const uint32_t counter = params.counter + static_cast<uint32_t>(firstBlock);

            pool.emplace_back(xorChunk, fn, in + offset, out + offset, end - offset,
                              std::cref(params), counter);
            firstBlock += blocks;
        }
    } catch (...) {
        for (auto& t : pool) {
            t.join();
        }
        throw;
    }
    for (auto& t : pool) {
        t.join();
    }
    const auto stop = std::chrono::steady_clock::now();

    if (usedThreads) {
        *usedThreads = static_cast<int>(threadCount);
    }
    return std::chrono::duration_cast<std::chrono::nanoseconds>(stop - start).count();
}

bool readFile(const std::filesystem::path& path, std::vector<uint8_t>& data, std::string& error) {
    std::error_code ec;
    const auto size = std::filesystem::file_size(path, ec);
    if (ec) {
        error = "cannot read file size: " + ec.message();
        return false;
    }
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        error = "cannot open file for reading";
        return false;
    }
    data.resize(static_cast<size_t>(size));
    if (size > 0 && !file.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(size))) {
        error = "read error";
        return false;
    }
    return true;
}

bool writeFile(const std::filesystem::path& path, const std::vector<uint8_t>& data, std::string& error) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) {
        error = "cannot open file for writing";
        return false;
    }
    if (!data.empty() && !file.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()))) {
        error = "write error";
        return false;
    }
    return true;
}

}
