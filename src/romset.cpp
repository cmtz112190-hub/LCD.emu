#include "romset.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>

extern "C" char* stbi_zlib_decode_noheader_malloc(const char* buffer, int len, int* outlen);

bool readFile(const std::string& path, std::vector<uint8_t>& out) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return false; }
    out.resize((size_t)n);
    bool ok = n == 0 || fread(out.data(), 1, (size_t)n, f) == (size_t)n;
    fclose(f);
    return ok;
}

static uint32_t rd16(const uint8_t* p) { return p[0] | (p[1] << 8); }
static uint32_t rd32(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }

// Minimal zip reader: walks the central directory, supports stored + deflate.
bool readZip(const std::string& path, std::vector<ZipEntry>& out) {
    std::vector<uint8_t> z;
    if (!readFile(path, z) || z.size() < 22) return false;
    // find end-of-central-directory record
    long eocd = -1;
    for (long i = (long)z.size() - 22; i >= 0 && i >= (long)z.size() - 22 - 65535; i--)
        if (rd32(&z[i]) == 0x06054b50) { eocd = i; break; }
    if (eocd < 0) return false;
    uint32_t count = rd16(&z[eocd + 10]);
    uint32_t cdOff = rd32(&z[eocd + 16]);
    size_t p = cdOff;
    for (uint32_t e = 0; e < count; e++) {
        if (p + 46 > z.size() || rd32(&z[p]) != 0x02014b50) return false;
        uint32_t method = rd16(&z[p + 10]);
        uint32_t csize = rd32(&z[p + 20]);
        uint32_t usize = rd32(&z[p + 24]);
        uint32_t nlen = rd16(&z[p + 28]), xlen = rd16(&z[p + 30]), clen = rd16(&z[p + 32]);
        uint32_t lho = rd32(&z[p + 42]);
        std::string name((const char*)&z[p + 46], nlen);
        p += 46 + nlen + xlen + clen;
        if (name.empty() || name.back() == '/') continue;
        if (lho + 30 > z.size() || rd32(&z[lho]) != 0x04034b50) continue;
        size_t dataOff = lho + 30 + rd16(&z[lho + 26]) + rd16(&z[lho + 28]);
        if (dataOff + csize > z.size()) continue;
        ZipEntry ent; ent.name = name;
        if (method == 0) {
            ent.data.assign(z.begin() + dataOff, z.begin() + dataOff + csize);
        } else if (method == 8) {
            int outLen = 0;
            char* d = stbi_zlib_decode_noheader_malloc((const char*)&z[dataOff], (int)csize, &outLen);
            if (!d) continue;
            ent.data.assign((uint8_t*)d, (uint8_t*)d + outLen);
            free(d);
            if (usize && ent.data.size() != usize) continue;
        } else continue;
        out.push_back(std::move(ent));
    }
    return true;
}

// ---- SHA-1 (public domain style, after Steve Reid) ----
namespace {
struct Sha1 {
    uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
    static uint32_t rol(uint32_t v, int b) { return (v << b) | (v >> (32 - b)); }
    void block(const uint8_t* b) {
        uint32_t w[80];
        for (int i = 0; i < 16; i++) w[i] = (b[i * 4] << 24) | (b[i * 4 + 1] << 16) | (b[i * 4 + 2] << 8) | b[i * 4 + 3];
        for (int i = 16; i < 80; i++) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        uint32_t a = h[0], bb = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; i++) {
            uint32_t f, k;
            if (i < 20)      { f = (bb & c) | (~bb & d); k = 0x5A827999; }
            else if (i < 40) { f = bb ^ c ^ d; k = 0x6ED9EBA1; }
            else if (i < 60) { f = (bb & c) | (bb & d) | (c & d); k = 0x8F1BBCDC; }
            else             { f = bb ^ c ^ d; k = 0xCA62C1D6; }
            uint32_t t = rol(a, 5) + f + e + k + w[i];
            e = d; d = c; c = rol(bb, 30); bb = a; a = t;
        }
        h[0] += a; h[1] += bb; h[2] += c; h[3] += d; h[4] += e;
    }
};
}

std::string sha1Hex(const uint8_t* data, size_t len) {
    Sha1 s;
    size_t i = 0;
    for (; i + 64 <= len; i += 64) s.block(data + i);
    uint8_t tail[128] = {0};
    size_t rem = len - i;
    memcpy(tail, data + i, rem);
    tail[rem] = 0x80;
    size_t tl = (rem < 56) ? 64 : 128;
    uint64_t bits = (uint64_t)len * 8;
    for (int k = 0; k < 8; k++) tail[tl - 1 - k] = (uint8_t)(bits >> (8 * k));
    s.block(tail);
    if (tl == 128) s.block(tail + 64);
    char hex[41];
    for (int k = 0; k < 5; k++) snprintf(hex + k * 8, 9, "%08x", s.h[k]);
    return std::string(hex, 40);
}
