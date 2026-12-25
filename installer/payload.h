// payload.h - files packed onto the end of a setup exe, so one file is enough.
//
// Layout of a packed setup:  [the exe itself][file data][index][footer]
//   footer (24 bytes): "VERSPAK1", u64 index offset, u64 index size
//   index entry:       u16 path length, path (UTF-8, '/' separated),
//                      u8 method (0 stored, 1 LZMS), u64 offset, u64 packed size, u64 size
// Compression uses the Windows Compression API (cabinet.dll), so no extra
// library is needed. Written by pack.cpp, read by install_core.h and qtstub.cpp.
#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <compressapi.h>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#pragma comment(lib, "cabinet.lib")

namespace pak {
namespace fs = std::filesystem;

inline constexpr char kMagic[8] = {'V', 'E', 'R', 'S', 'P', 'A', 'K', '1'};
enum : uint8_t { kStored = 0, kLzms = 1 };

struct Entry {
    std::string path;
    uint8_t method = kStored;
    uint64_t offset = 0, packed = 0, size = 0;
};

// Compress with LZMS; falls back to storing when that is not smaller.
inline uint8_t Pack(const std::vector<char>& in, std::vector<char>& out) {
    COMPRESSOR_HANDLE h = nullptr;
    if (!in.empty() && CreateCompressor(COMPRESS_ALGORITHM_LZMS, nullptr, &h)) {
        SIZE_T need = 0;
        Compress(h, in.data(), in.size(), nullptr, 0, &need);
        if (need) {
            out.resize(need);
            SIZE_T got = 0;
            if (Compress(h, in.data(), in.size(), out.data(), out.size(), &got) && got < in.size()) {
                out.resize(got);
                CloseCompressor(h);
                return kLzms;
            }
        }
        CloseCompressor(h);
    }
    out = in;
    return kStored;
}

inline bool Unpack(uint8_t method, const std::vector<char>& in, uint64_t size, std::vector<char>& out) {
    if (method == kStored) { out = in; return out.size() == size; }
    DECOMPRESSOR_HANDLE h = nullptr;
    if (!CreateDecompressor(COMPRESS_ALGORITHM_LZMS, nullptr, &h)) return false;
    out.resize((size_t)size);
    SIZE_T got = 0;
    BOOL ok = Decompress(h, in.data(), in.size(), out.data(), out.size(), &got);
    CloseDecompressor(h);
    return ok && got == size;
}

template <class T> inline bool Get(std::istream& s, T& v) { return (bool)s.read((char*)&v, sizeof v); }

// Read the index of a packed file. False when the file carries no payload.
inline bool ReadIndex(const fs::path& file, std::vector<Entry>& out) {
    std::ifstream f(file, std::ios::binary);
    if (!f) return false;
    f.seekg(0, std::ios::end);
    int64_t len = (int64_t)f.tellg();
    if (len < 24) return false;
    f.seekg(len - 24);
    char magic[8];
    uint64_t at = 0, n = 0;
    if (!f.read(magic, 8) || std::memcmp(magic, kMagic, 8) != 0 || !Get(f, at) || !Get(f, n)) return false;
    if (at + n > (uint64_t)len) return false;
    f.seekg((std::streamoff)at);
    uint64_t end = at + n;
    while ((uint64_t)f.tellg() < end) {
        Entry e;
        uint16_t pl = 0;
        if (!Get(f, pl)) return false;
        e.path.resize(pl);
        if (!f.read(e.path.data(), pl) || !Get(f, e.method) || !Get(f, e.offset) || !Get(f, e.packed) || !Get(f, e.size))
            return false;
        out.push_back(std::move(e));
    }
    return true;
}

inline bool HasPrefix(const fs::path& file, const std::string& prefix) {
    std::vector<Entry> idx;
    if (!ReadIndex(file, idx)) return false;
    for (auto& e : idx) if (e.path.rfind(prefix, 0) == 0) return true;
    return false;
}

// Extract every entry whose path starts with prefix into dest (prefix removed).
inline bool Extract(const fs::path& file, const std::string& prefix, const fs::path& dest) {
    std::vector<Entry> idx;
    if (!ReadIndex(file, idx)) return false;
    std::ifstream f(file, std::ios::binary);
    std::error_code ec;
    for (auto& e : idx) {
        if (e.path.rfind(prefix, 0) != 0) continue;
        std::vector<char> packed((size_t)e.packed), raw;
        f.seekg((std::streamoff)e.offset);
        if (!f.read(packed.data(), packed.size()) || !Unpack(e.method, packed, e.size, raw)) return false;
        fs::path to = dest / fs::u8path(e.path.substr(prefix.size()));
        fs::create_directories(to.parent_path(), ec);
        std::ofstream o(to, std::ios::binary);
        if (!o.write(raw.data(), raw.size())) return false;
    }
    return true;
}

}  // namespace pak
