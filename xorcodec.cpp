#include "xorcodec.h"

namespace xorcodec {
namespace {

int hexDigit(char c)
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

} // namespace

bool parseHexKey(const char* hex, std::size_t length, Key& out)
{
    if (hex == nullptr || length != kKeySize * 2) {
        return false;
    }

    Key key{};
    for (std::size_t i = 0; i < kKeySize; ++i) {
        const int hi = hexDigit(hex[i * 2]);
        const int lo = hexDigit(hex[i * 2 + 1]);
        if (hi < 0 || lo < 0) {
            return false;
        }
        key[i] = static_cast<unsigned char>((hi << 4) | lo);
    }

    out = key;
    return true;
}

void applyXor(unsigned char* data,
              std::size_t size,
              const Key& key,
              std::uint64_t streamOffset)
{
    if (data == nullptr) {
        return;
    }

    std::size_t keyIndex = static_cast<std::size_t>(streamOffset % kKeySize);
    for (std::size_t i = 0; i < size; ++i) {
        data[i] ^= key[keyIndex];
        if (++keyIndex == kKeySize) {
            keyIndex = 0;
        }
    }
}

} // namespace xorcodec
