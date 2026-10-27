#include "pch.h"
#include <cstdint>
extern "C" __declspec(dllexport)
void chacha20_xor(const uint8_t* in, uint8_t* out, size_t len,
    const uint8_t* key, const uint8_t* nonce, uint32_t counter)
{
    // TODO
}