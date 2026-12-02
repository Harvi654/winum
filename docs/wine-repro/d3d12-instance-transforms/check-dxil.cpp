// SPDX-License-Identifier: MIT
// Verify the container signature with the retail hash from the pinned DXC source.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <limits>
#include <vector>

void ComputeHashRetail(const unsigned char *, unsigned int, unsigned char *);

int main(int argc, char **argv)
{
    if (argc < 2)
        return 2;

    for (int i = 1; i < argc; ++i)
    {
        std::ifstream input(argv[i], std::ios::binary);
        std::vector<unsigned char> data((std::istreambuf_iterator<char>(input)),
                                        std::istreambuf_iterator<char>());
        constexpr unsigned version_offset = 20;
        constexpr unsigned size_offset = 24;
        if (data.size() < 32 || data.size() > std::numeric_limits<unsigned int>::max() ||
                std::memcmp(data.data(), "DXBC", 4))
        {
            std::fprintf(stderr, "%s: invalid DXIL container\n", argv[i]);
            return 1;
        }
        uint32_t size;
        std::memcpy(&size, data.data() + size_offset, sizeof(size));
        unsigned char digest[16] = {};
        ComputeHashRetail(data.data() + version_offset,
                          static_cast<unsigned int>(data.size()) - version_offset, digest);
        if (size != data.size() || std::memcmp(digest, data.data() + 4, sizeof(digest)))
        {
            std::fprintf(stderr, "%s: retail DXIL signature mismatch\n", argv[i]);
            return 1;
        }
        std::printf("%s: retail DXIL signature OK\n", argv[i]);
    }
}
