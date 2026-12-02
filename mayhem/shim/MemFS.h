// In-memory flat filesystem backing the LittleFS and SdFat shims. Each input starts from a reset
// filesystem (MemFS::reset), so results depend only on that input.
#pragma once
#include <map>
#include <string>
#include <vector>
#include <stdint.h>

struct MemFS {
    std::map<std::string, std::vector<uint8_t>> files;
    static std::string norm(const char *p) {
        std::string s(p ? p : "");
        while (!s.empty() && s[0] == '/') s.erase(0, 1);
        while (!s.empty() && s.back() == '/') s.pop_back();
        return s;
    }
    bool isDir(const std::string &n) const {
        if (n.empty()) return true;
        auto it = files.lower_bound(n + "/");
        return it != files.end() && it->first.compare(0, n.size() + 1, n + "/") == 0;
    }
    // Direct children of directory `d` (files only; subdirectories reported once by name).
    std::vector<std::string> children(const std::string &d) const {
        std::vector<std::string> out;
        std::string pre = d.empty() ? "" : d + "/";
        for (auto &kv : files) {
            if (kv.first.compare(0, pre.size(), pre) != 0) continue;
            std::string rest = kv.first.substr(pre.size());
            auto sl = rest.find('/');
            std::string child = pre + rest.substr(0, sl);
            if (out.empty() || out.back() != child) out.push_back(child);
        }
        return out;
    }
    void reset() { files.clear(); }
};
