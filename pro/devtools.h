#pragma once
// Qt-free developer utilities: CRC-32, Adler-32, chmod conversion, colour conversion.
#include <cmath>
#include <cstdint>
#include <string>
namespace cc {
inline uint32_t crc32(const std::string &s) { uint32_t c = 0xFFFFFFFFu; for (unsigned char b : s) { c ^= b; for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u))); } return ~c; }
inline uint32_t adler32(const std::string &s) { uint32_t a = 1, b = 0; for (unsigned char c : s) { a = (a + c) % 65521u; b = (b + a) % 65521u; } return (b << 16) | a; }
inline std::string chmod_symbolic(int oct) { std::string o; for (int shift = 6; shift >= 0; shift -= 3) { int d = (oct >> shift) & 7; o += (d & 4) ? 'r' : '-'; o += (d & 2) ? 'w' : '-'; o += (d & 1) ? 'x' : '-'; } return o; }
inline int chmod_octal(const std::string &sym) { if (sym.size() != 9) return -1; int v = 0; for (int i = 0; i < 9; ++i) { char c = sym[i], want = "rwxrwxrwx"[i]; v <<= 1; if (c == want) v |= 1; else if (c != '-') return -1; } return v; }
inline void rgb_to_hsl(int r, int g, int b, double &h, double &s, double &l) {
    double R = r / 255.0, G = g / 255.0, B = b / 255.0, mx = std::fmax(R, std::fmax(G, B)), mn = std::fmin(R, std::fmin(G, B)), d = mx - mn; l = (mx + mn) / 2; h = 0; s = 0; if (d == 0) return;
    s = d / (1 - std::fabs(2 * l - 1)); if (mx == R) h = std::fmod((G - B) / d, 6); else if (mx == G) h = (B - R) / d + 2; else h = (R - G) / d + 4; h *= 60; if (h < 0) h += 360; }
}
