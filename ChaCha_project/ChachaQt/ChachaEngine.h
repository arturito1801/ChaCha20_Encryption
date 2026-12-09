#pragma once
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

using ChachaFn = void (*)(uint32_t* states, size_t pairs);

struct ChachaParams {
    uint8_t key[32] = {};
    uint8_t nonce[12] = {};
    uint32_t counter = 0;
};

namespace engine {

const int kMinThreads = 1;
const int kMaxThreads = 64;
const size_t kBlockSize = 64;

int logicalProcessorCount();

bool cpuHasAvx2();

std::string cpuName();

long long processParallel(ChachaFn fn, const uint8_t* in, uint8_t* out, size_t len,
                          const ChachaParams& params, int threads, int* usedThreads = nullptr);

bool readFile(const std::filesystem::path& path, std::vector<uint8_t>& data, std::string& error);
bool writeFile(const std::filesystem::path& path, const std::vector<uint8_t>& data, std::string& error);

}
