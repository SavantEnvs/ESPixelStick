// Host shim of the ESP8266 core's fs::FS / fs::File API over MemFS.
#pragma once
#include <Arduino.h>
#include "MemFS.h"
#include <memory>

enum SeekMode { SeekSet = 0, SeekCur = 1, SeekEnd = 2 };

namespace fs {
class File : public Print {
public:
    File() {}
    File(MemFS *fs, const std::string &path, bool write, bool append, bool dir)
        : fs_(fs), path_(path), write_(write), dir_(dir) {
        if (!dir && append) pos_ = data().size();
        if (dir) kids_ = fs->children(path);
    }
    explicit operator bool() const { return fs_ != nullptr; }
    size_t write(uint8_t c) { return write(&c, 1); }
    size_t write(const uint8_t *b, size_t n) {
        if (!fs_ || !write_ || dir_ || !n) return 0;
        auto &d = data();
        if (pos_ + n > d.size()) d.resize(pos_ + n);
        memcpy(d.data() + pos_, b, n); pos_ += n; return n;
    }
    size_t write(const char *s) { return write((const uint8_t *)s, strlen(s)); }
    template <typename T> size_t print(const T &v) { String s(v); return write((const uint8_t *)s.c_str(), s.length()); }
    template <typename T> size_t println(const T &v) { return print(v) + print("\n"); }
    int available() { return (fs_ && !dir_) ? (int)(data().size() - std::min(pos_, data().size())) : 0; }
    int read() { uint8_t c; return read(&c, 1) == 1 ? c : -1; }
    size_t read(uint8_t *b, size_t n) {
        if (!fs_ || dir_) return 0;
        auto &d = data();
        if (!n || pos_ >= d.size()) return 0;
        n = std::min(n, d.size() - pos_);
        memcpy(b, d.data() + pos_, n); pos_ += n; return n;
    }
    size_t readBytes(char *b, size_t n) { return read((uint8_t *)b, n); }
    String readString() { String s; int c; while ((c = read()) >= 0) s += (char)c; return s; }
    bool seek(uint32_t p, SeekMode m = SeekSet) {
        if (!fs_ || dir_) return false;
        size_t base = m == SeekSet ? 0 : m == SeekCur ? pos_ : data().size();
        size_t np = base + p;
        if (np > data().size()) return false;
        pos_ = np; return true;
    }
    size_t position() const { return pos_; }
    size_t size() { return (fs_ && !dir_) ? data().size() : 0; }
    void flush() {}
    void close() { fs_ = nullptr; }
    bool isDirectory() const { return dir_; }
    const char *name() const { auto p = path_.rfind('/'); nm_ = p == std::string::npos ? path_ : path_.substr(p + 1); return nm_.c_str(); }
    const char *fullName() const { return path_.c_str(); }
    File openNextFile() {
        if (!fs_ || !dir_ || next_ >= kids_.size()) return File();
        const std::string &k = kids_[next_++];
        return File(fs_, k, false, false, fs_->isDir(k));
    }
    void rewindDirectory() { next_ = 0; }
    time_t getLastWrite() { return 0; }
private:
    std::vector<uint8_t> &data() { return fs_->files[path_]; }
    MemFS *fs_ = nullptr;
    std::string path_;
    mutable std::string nm_;
    size_t pos_ = 0;
    bool write_ = false, dir_ = false;
    std::vector<std::string> kids_;
    size_t next_ = 0;
};

class FS {
public:
    MemFS mem;
    bool begin() { return true; }
    void end() { ends++; }
    File open(const char *path, const char *mode = "r") {
        std::string n = MemFS::norm(path);
        bool w = mode && (mode[0] == 'w' || mode[0] == 'a');
        bool a = mode && mode[0] == 'a';
        if (!w) {
            if (mem.isDir(n)) return File(&mem, n, false, false, true);
            if (!mem.files.count(n)) return File();
        } else if (mode[0] == 'w') {
            mem.files[n].clear();
        } else {
            mem.files[n];
        }
        return File(&mem, n, w, a, false);
    }
    File open(const String &path, const char *mode = "r") { return open(path.c_str(), mode); }
    bool exists(const char *path) { std::string n = MemFS::norm(path); return mem.files.count(n) || mem.isDir(n); }
    bool exists(const String &path) { return exists(path.c_str()); }
    bool remove(const char *path) { return mem.files.erase(MemFS::norm(path)) > 0; }
    bool remove(const String &path) { return remove(path.c_str()); }
    bool rename(const char *a, const char *b) {
        auto it = mem.files.find(MemFS::norm(a));
        if (it == mem.files.end()) return false;
        auto d = std::move(it->second); mem.files.erase(it); mem.files[MemFS::norm(b)] = std::move(d); return true;
    }
    bool rename(const String &a, const String &b) { return rename(a.c_str(), b.c_str()); }
    bool mkdir(const char *) { return true; }
    bool mkdir(const String &) { return true; }
    size_t totalBytes() { return 0x100000; }
    size_t usedBytes() { size_t n = 0; for (auto &kv : mem.files) n += kv.second.size(); return n; }
    int ends = 0;
};
} // namespace fs
using fs::File;
using fs::FS;
