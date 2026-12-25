// pack.exe - append files to a setup exe (see payload.h for the format).
//
//   pack --stub setup.exe --out dist\Setup.exe  <archive path>=<disk path>[:tracked] ...
//
// A disk path may be a file or a folder (packed recursively). ":tracked" keeps
// only files that git tracks (leaves out local scratch files). A disk path that
// starts with "?" is optional: skipped with a note when it does not exist.
// Build: cl /std:c++20 /EHsc /O2 /MT pack.cpp
#include "payload.h"

#include <cstdio>
#include <set>

namespace fs = std::filesystem;

static std::set<fs::path> TrackedFiles(const fs::path& dir) {
    std::set<fs::path> out;
    std::wstring cmd = L"git -C \"" + dir.wstring() + L"\" ls-files -z";
    FILE* p = _wpopen(cmd.c_str(), L"rb");
    if (!p) return out;
    std::string all;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, p)) > 0) all.append(buf, n);
    _pclose(p);
    size_t a = 0;
    for (size_t i = 0; i < all.size(); ++i)
        if (all[i] == 0) { out.insert(fs::weakly_canonical(dir / fs::u8path(all.substr(a, i - a)))); a = i + 1; }
    return out;
}

struct Item { std::string archive; fs::path disk; };

static std::string U8(const fs::path& p) {   // generic ('/') UTF-8 path as std::string
    auto u = p.generic_u8string();
    return std::string(u.begin(), u.end());
}

int wmain(int argc, wchar_t** argv) {
    fs::path stub, outPath;
    std::vector<Item> items;
    for (int i = 1; i < argc; ++i) {
        std::wstring a = argv[i];
        if (a == L"--stub" && i + 1 < argc) { stub = argv[++i]; continue; }
        if (a == L"--out" && i + 1 < argc) { outPath = argv[++i]; continue; }
        size_t eq = a.find(L'=');
        if (eq == std::wstring::npos) { fwprintf(stderr, L"pack: bad argument %ls\n", a.c_str()); return 2; }
        std::wstring arch = a.substr(0, eq), disk = a.substr(eq + 1);
        bool optional = !disk.empty() && disk[0] == L'?';
        if (optional) disk = disk.substr(1);
        bool tracked = disk.size() > 8 && disk.compare(disk.size() - 8, 8, L":tracked") == 0;
        if (tracked) disk = disk.substr(0, disk.size() - 8);
        std::error_code ec;
        if (!fs::exists(disk, ec)) {
            if (optional) { fwprintf(stdout, L"  (skipped, not found: %ls)\n", disk.c_str()); continue; }
            fwprintf(stderr, L"pack: not found: %ls\n", disk.c_str());
            return 1;
        }
        std::string prefix = U8(fs::path(arch));
        if (fs::is_regular_file(disk, ec)) { items.push_back({prefix, disk}); continue; }
        std::set<fs::path> keep;
        if (tracked) keep = TrackedFiles(disk);
        for (auto& e : fs::recursive_directory_iterator(disk, ec)) {
            if (!e.is_regular_file()) continue;
            if (tracked && !keep.count(fs::weakly_canonical(e.path()))) continue;
            items.push_back({prefix + "/" + U8(fs::relative(e.path(), disk)), e.path()});
        }
    }
    if (stub.empty() || outPath.empty()) { fwprintf(stderr, L"usage: pack --stub <exe> --out <exe> name=path ...\n"); return 2; }

    std::error_code ec;
    fs::create_directories(outPath.parent_path(), ec);
    if (!fs::copy_file(stub, outPath, fs::copy_options::overwrite_existing, ec)) {
        fwprintf(stderr, L"pack: cannot write %ls\n", outPath.c_str());
        return 1;
    }
    std::fstream out(outPath, std::ios::binary | std::ios::in | std::ios::out | std::ios::ate);
    std::vector<pak::Entry> index;
    uint64_t rawTotal = 0, packedTotal = 0;
    for (auto& it : items) {
        std::ifstream f(it.disk, std::ios::binary);
        std::vector<char> raw((std::istreambuf_iterator<char>(f)), {}), packed;
        pak::Entry e;
        e.path = it.archive;
        e.size = raw.size();
        e.method = pak::Pack(raw, packed);
        e.packed = packed.size();
        e.offset = (uint64_t)out.tellp();
        out.write(packed.data(), packed.size());
        rawTotal += e.size;
        packedTotal += e.packed;
        index.push_back(std::move(e));
    }
    uint64_t at = (uint64_t)out.tellp();
    for (auto& e : index) {
        uint16_t pl = (uint16_t)e.path.size();
        out.write((char*)&pl, 2);
        out.write(e.path.data(), pl);
        out.write((char*)&e.method, 1);
        out.write((char*)&e.offset, 8);
        out.write((char*)&e.packed, 8);
        out.write((char*)&e.size, 8);
    }
    uint64_t n = (uint64_t)out.tellp() - at;
    out.write(pak::kMagic, 8);
    out.write((char*)&at, 8);
    out.write((char*)&n, 8);
    out.close();
    wprintf(L"  packed %zu files, %.1f MB -> %.1f MB\n", index.size(), rawTotal / 1048576.0, packedTotal / 1048576.0);
    return 0;
}
