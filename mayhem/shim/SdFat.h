// Host shim of the greiman/SdFat v2 API surface ESPixelStick uses (SdFs/FsFile) over MemFS.
#pragma once
#include <Arduino.h>
#include <FS.h>

typedef int oflag_t;
#define O_RDONLY 0x00
#define O_READ O_RDONLY
#define O_WRONLY 0x01
#define O_RDWR 0x02
#define O_WRITE O_WRONLY
#define O_APPEND 0x08
#define O_CREAT 0x10
#define O_TRUNC 0x20
#define O_AT_END 0x40
#define SHARED_SPI 0
#define DEDICATED_SPI 1
#define SD_SCK_MHZ(m) (1000000UL * (m))
#define HAS_SDIO_CLASS 0
#define SD_CS_PIN 15

struct SdSpiConfig { SdSpiConfig(uint8_t, uint8_t, uint32_t) {} };
struct csd_t { uint8_t csd[16]; uint32_t capacity() const { return 0x100000; } };
struct cid_t { uint8_t cid[16]; };
class SdCard {
public:
    uint8_t errorCode() const { return 0; }
    bool readCSD(csd_t *c) { memset(c, 0, sizeof *c); return true; }
    bool readCID(cid_t *c) { memset(c, 0, sizeof *c); return true; }
    uint32_t sectorCount() { return 0x100000 / 512; }
};
class FsVolume { public: uint8_t fatType() const { return 32; } uint32_t clusterCount() { return 4096; } uint32_t sectorsPerCluster() { return 1; } };

// SdFat FsDateTime.h packing macros (FAT date/time encoding).
#define FS_DATE(y, m, d) ((uint16_t)((((y) - 1980) << 9) | ((m) << 5) | (d)))
#define FS_TIME(h, m, s) ((uint16_t)(((h) << 11) | ((m) << 5) | ((s) >> 1)))
#define FS_YEAR(d) (1980 + ((d) >> 9))
#define FS_MONTH(d) (((d) >> 5) & 0XF)
#define FS_DAY(d) ((d) & 0X1F)
#define FS_HOUR(t) ((t) >> 11)
#define FS_MINUTE(t) (((t) >> 5) & 0X3F)
#define FS_SECOND(t) (2 * ((t) & 0X1F))
namespace FsDateTime { inline void setCallback(void (*)(uint16_t *, uint16_t *, uint8_t *)) {} }

class SdFs;
extern SdFs *g_sdShimFs;

class FsFile {
public:
    bool open(const char *path, oflag_t oflag = O_RDONLY);
    bool open(FsFile *dir, const char *path, oflag_t oflag = O_RDONLY) { (void)dir; return open(path, oflag); }
    bool openNext(FsFile *dir, oflag_t oflag = O_RDONLY);
    explicit operator bool() const { return (bool)f_; }
    bool isOpen() const { return (bool)f_; }
    bool close() { bool o = (bool)f_; f_ = fs::File(); return o; }
    int read() { return f_.read(); }
    int read(void *b, size_t n) { return (int)f_.read((uint8_t *)b, n); }
    size_t write(const void *b, size_t n) { return f_.write((const uint8_t *)b, n); }
    size_t write(uint8_t c) { return f_.write(c); }
    template <typename T> size_t print(const T &v) { return f_.print(v); }
    template <typename T> size_t println(const T &v) { return f_.println(v); }
    bool seek(uint64_t p) { return f_.seek((uint32_t)p); }
    bool seekSet(uint64_t p) { return seek(p); }
    bool seekCur(int64_t o) { return f_.seek((uint32_t)(f_.position() + o)); }
    bool seekEnd(int64_t o = 0) { return f_.seek((uint32_t)(f_.size() + o)); }
    uint64_t position() const { return f_.position(); }
    uint64_t curPosition() const { return f_.position(); }
    uint64_t size() { return f_.size(); }
    uint64_t fileSize() { return f_.size(); }
    int available() { return f_.available(); }
    String readString() { return f_.readString(); }
    void flush() {}
    bool sync() { return true; }
    bool isDirectory() const { return f_.isDirectory(); }
    bool isDir() const { return f_.isDirectory(); }
    bool isHidden() const { return false; }
    bool isFile() const { return (bool)f_ && !f_.isDirectory(); }
    size_t getName(char *name, size_t len) { if (!len) return 0; snprintf(name, len, "%s", f_.name()); return strlen(name); }
    const char *name() const { return f_.name(); }
    bool getCreateDateTime(uint16_t *d, uint16_t *t) { *d = 0x5821; *t = 0; return true; }
    bool getModifyDateTime(uint16_t *d, uint16_t *t) { *d = 0x5821; *t = 0; return true; }
    bool rewindDirectory() { f_.rewindDirectory(); return true; }
    fs::File f_;
};
typedef FsFile SdFile;
typedef FsFile File32;

class SdFs : public fs::FS {
public:
    SdFs() { g_sdShimFs = this; }
    bool begin(...) { return true; }
    void end() {}
    SdCard *card() { return &card_; }
    FsVolume *vol() { return &vol_; }
    bool chdir(const char * = "/") { return true; }
    uint64_t totalBytes() { return 0x100000; }
    FsFile open(const char *path, oflag_t oflag = O_RDONLY) { FsFile f; f.open(path, oflag); return f; }
    FsFile open(const String &path, oflag_t oflag = O_RDONLY) { return open(path.c_str(), oflag); }
    fs::File open(const char *path, const char *mode) { return fs::FS::open(path, mode); }
    SdCard card_;
    FsVolume vol_;
};
typedef SdFs SdFat;

inline bool FsFile::open(const char *path, oflag_t oflag) {
    const char *mode = (oflag & O_APPEND) ? "a" : (oflag & (O_WRONLY | O_RDWR)) ? ((oflag & O_TRUNC) ? "w" : "a") : "r";
    f_ = g_sdShimFs->open(path, mode);
    if ((bool)f_ && (oflag & (O_WRONLY | O_RDWR)) && !(oflag & O_APPEND)) f_.seek(0);
    return (bool)f_;
}
inline bool FsFile::openNext(FsFile *dir, oflag_t) {
    f_ = dir->f_.openNextFile();
    return (bool)f_;
}
