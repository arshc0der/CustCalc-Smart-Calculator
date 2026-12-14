#pragma once
// Qt-free helpers for backup / sync: list merging and safe project-name handling.
#include <cctype>
#include <set>
#include <string>
#include <vector>
namespace cc {
// Keeps everything in `primary` first, then adds entries from `other` that are new; no duplicates; at most maxn entries.
inline std::vector<std::string> merge_lists(const std::vector<std::string> &primary, const std::vector<std::string> &other, size_t maxn) {
    std::vector<std::string> out; std::set<std::string> seen; for (const auto &v : primary) if (seen.insert(v).second) out.push_back(v); for (const auto &v : other) if (seen.insert(v).second) out.push_back(v);
    if (out.size() > maxn) out.resize(maxn); return out; }
// Project names from a backup become file names. Only letters, digits, space, '-' and '_' survive, so "../../x" can never escape the projects folder.
inline std::string sanitize_name(const std::string &s) {
    std::string o; for (unsigned char c : s) if (std::isalnum(c) || c == ' ' || c == '-' || c == '_') o += char(c);
    size_t a = o.find_first_not_of(' '), b = o.find_last_not_of(' '); o = a == std::string::npos ? "" : o.substr(a, b - a + 1); if (o.size() > 64) o.resize(64); return o; }
}
