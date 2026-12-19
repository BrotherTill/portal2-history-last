// SPDX-License-Identifier: GPL-3.0-only
#include "layout.hpp"
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <vector>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

int main(int argc, char **argv) {
    using namespace workshop;
    if (argc != 8)
        return 2;
    U args[7]{};
    for (int i = 0; i < 7; ++i) {
        char *end;
        errno = 0;
        auto value = std::strtoull(argv[i + 1], &end, 10);
        if (errno || *end || end == argv[i + 1] || value > UINT32_MAX)
            return 2;
        args[i] = static_cast<U>(value);
    }
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
#endif
    std::vector<unsigned char> bytes;
    unsigned char chunk[65536];
    while (auto n = std::fread(chunk, 1, sizeof(chunk), stdin)) {
        if (bytes.size() + n > 64 * 1024 * 1024)
            return 3;
        bytes.insert(bytes.end(), chunk, chunk + n);
    }
    if (std::ferror(stdin) || bytes.size() > UINT32_MAX - args[0])
        return 3;
    Range all{args[0], static_cast<U>(bytes.size())};
    Image img{bytes.data(), args[0], {args[1], args[2]}, {args[3], args[4]}, {args[5], args[6]}};
    for (auto r : {img.code, img.constants, img.data})
        if (!all.has(r.start, r.length))
            return 3;
    auto layout = img.resolve();
    std::printf("%x %x\n", layout.pending, layout.history);
}
