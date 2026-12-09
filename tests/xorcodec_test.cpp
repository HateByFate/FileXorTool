#include "xorcodec.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool ok, const char* what, int line)
{
    ++g_checks;
    if (!ok) {
        ++g_failures;
        std::fprintf(stderr, "FAIL (строка %d): %s\n", line, what);
    }
}

#define CHECK(cond) check((cond), #cond, __LINE__)

// Детерминированный генератор, чтобы тесты были воспроизводимы.
std::vector<unsigned char> pseudoRandom(std::size_t size, unsigned seed)
{
    std::vector<unsigned char> data(size);
    for (std::size_t i = 0; i < size; ++i) {
        seed = seed * 1103515245u + 12345u;
        data[i] = static_cast<unsigned char>(seed >> 16);
    }
    return data;
}

void testParseHexKey()
{
    xorcodec::Key key{};

    CHECK(xorcodec::parseHexKey("00112233aabbccdd", 16, key));
    CHECK(key[0] == 0x00 && key[1] == 0x11 && key[2] == 0x22 && key[3] == 0x33);
    CHECK(key[4] == 0xAA && key[5] == 0xBB && key[6] == 0xCC && key[7] == 0xDD);

    CHECK(xorcodec::parseHexKey("00AbCdEf12345678", 16, key));
    CHECK(key[1] == 0xAB && key[2] == 0xCD && key[3] == 0xEF);

    const xorcodec::Key before = key;
    CHECK(!xorcodec::parseHexKey("0011", 4, key));
    CHECK(!xorcodec::parseHexKey("00112233aabbccd", 15, key));
    CHECK(!xorcodec::parseHexKey("00112233aabbccddee", 18, key));
    CHECK(!xorcodec::parseHexKey("zz112233aabbccdd", 16, key));
    CHECK(!xorcodec::parseHexKey("00112233aabbccd", 16, key)); // '\0' в середине
    CHECK(!xorcodec::parseHexKey(nullptr, 16, key));
    CHECK(key == before);

    CHECK(xorcodec::parseHexKey("ffffffffffffffff", 16, key));
    CHECK(key[0] == 0xFF && key[7] == 0xFF);
}

void testZeroAndFullKey()
{
    const xorcodec::Key zero{};
    const std::vector<unsigned char> original = pseudoRandom(37, 1);

    std::vector<unsigned char> data = original;
    xorcodec::applyXor(data.data(), data.size(), zero, 0);
    CHECK(data == original);

    xorcodec::Key full{};
    full.fill(0xFF);
    xorcodec::applyXor(data.data(), data.size(), full, 0);
    for (std::size_t i = 0; i < original.size(); ++i) {
        CHECK(data[i] == static_cast<unsigned char>(~original[i]));
    }

    // XOR обратен сам себе.
    xorcodec::applyXor(data.data(), data.size(), full, 0);
    CHECK(data == original);
}

void testChunkingIsTransparent()
{
    const std::vector<unsigned char> original = pseudoRandom(1000, 42);
    xorcodec::Key key{};
    CHECK(xorcodec::parseHexKey("0102030405060708", 16, key));

    // Один вызов — эталон.
    std::vector<unsigned char> reference = original;
    xorcodec::applyXor(reference.data(), reference.size(), key, 0);

    // Разбиение на блоки произвольных размеров не должно менять результат.
    // Именно на этом ломался старый код с i % 8 внутри блока.
    const std::size_t chunkSizes[] = {1, 2, 3, 5, 7, 8, 9, 13, 64, 999};
    for (std::size_t chunk : chunkSizes) {
        std::vector<unsigned char> data = original;
        std::uint64_t offset = 0;
        for (std::size_t pos = 0; pos < data.size(); pos += chunk) {
            const std::size_t part = std::min(chunk, data.size() - pos);
            xorcodec::applyXor(data.data() + pos, part, key, offset);
            offset += part;
        }
        CHECK(data == reference);
    }
}

void testStreamOffset()
{
    xorcodec::Key key{};
    CHECK(xorcodec::parseHexKey("0a0b0c0d0e0f1011", 16, key));

    // Смещение 3 эквивалентно ключу, повёрнутому на 3 байта.
    xorcodec::Key rotated{};
    for (std::size_t i = 0; i < xorcodec::kKeySize; ++i) {
        rotated[i] = key[(i + 3) % xorcodec::kKeySize];
    }

    const std::vector<unsigned char> original = pseudoRandom(29, 7);
    std::vector<unsigned char> withOffset = original;
    std::vector<unsigned char> withRotation = original;

    xorcodec::applyXor(withOffset.data(), withOffset.size(), key, 3);
    xorcodec::applyXor(withRotation.data(), withRotation.size(), rotated, 0);
    CHECK(withOffset == withRotation);

    // Смещение, кратное длине ключа, не меняет поток.
    std::vector<unsigned char> bigOffset = original;
    xorcodec::applyXor(bigOffset.data(), bigOffset.size(), key, 8ull * 1000003ull);
    std::vector<unsigned char> zeroOffset = original;
    xorcodec::applyXor(zeroOffset.data(), zeroOffset.size(), key, 0);
    CHECK(bigOffset == zeroOffset);

    // Пустой буфер и nullptr безопасны.
    xorcodec::applyXor(nullptr, 10, key, 0);
    CHECK(true);
}

void testRoundTrip()
{
    xorcodec::Key key{};
    CHECK(xorcodec::parseHexKey("deadbeefcafebabe", 16, key));

    const std::vector<unsigned char> original = pseudoRandom(4096, 2026);
    std::vector<unsigned char> data = original;

    const std::size_t chunk = 333; // не кратно 8
    std::uint64_t offset = 0;
    for (std::size_t pos = 0; pos < data.size(); pos += chunk) {
        const std::size_t part = std::min(chunk, data.size() - pos);
        xorcodec::applyXor(data.data() + pos, part, key, offset);
        offset += part;
    }
    CHECK(data != original);

    offset = 0;
    for (std::size_t pos = 0; pos < data.size(); pos += chunk) {
        const std::size_t part = std::min(chunk, data.size() - pos);
        xorcodec::applyXor(data.data() + pos, part, key, offset);
        offset += part;
    }
    CHECK(data == original);
}

void testTextSample()
{
    // Ключ 01 00 00 00 00 00 00 00 меняет только байты 0, 8, 16, ...
    xorcodec::Key key{};
    key[0] = 0x01;

    std::vector<unsigned char> data{'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H',
                                    'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P'};
    xorcodec::applyXor(data.data(), data.size(), key, 0);

    const std::string expected = "@BCDEFGHHJKLMNOP";
    CHECK(std::string(data.begin(), data.end()) == expected);
}

} // namespace

int main()
{
    testParseHexKey();
    testZeroAndFullKey();
    testChunkingIsTransparent();
    testStreamOffset();
    testRoundTrip();
    testTextSample();

    if (g_failures == 0) {
        std::printf("OK: %d проверок\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "ПРОВАЛЕНО: %d из %d проверок\n", g_failures, g_checks);
    return 1;
}
