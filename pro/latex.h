#pragma once
// Qt-free converter from calculator syntax to LaTeX (for "Copy as LaTeX").
#include <cctype>
#include <string>
#include <vector>
namespace cc {
class LatexConv {
public:
    explicit LatexConv(const std::string &s) { size_t p = 0;
        while (p < s.size()) { unsigned char c = s[p]; if (std::isspace(c)) { ++p; continue; } size_t b = p;
            if (std::isdigit(c) || c == '.') { while (p < s.size() && (std::isdigit((unsigned char)s[p]) || s[p] == '.')) ++p;
                if (p < s.size() && (s[p] == 'e' || s[p] == 'E') && p + 1 < s.size() && (std::isdigit((unsigned char)s[p + 1]) || ((s[p + 1] == '-' || s[p + 1] == '+') && p + 2 < s.size() && std::isdigit((unsigned char)s[p + 2])))) { p += 2; while (p < s.size() && std::isdigit((unsigned char)s[p])) ++p; } }
            else if (std::isalpha(c) || c == '_') { while (p < s.size() && (std::isalnum((unsigned char)s[p]) || s[p] == '_')) ++p; } else ++p;
            t_.push_back(s.substr(b, p - b)); } }
    std::string run() { std::string r = E(); return r; }
private:
    std::vector<std::string> t_; size_t i_ = 0;
    std::string pk() const { return i_ < t_.size() ? t_[i_] : ""; }
    std::string E() { std::string l = T(); while (pk() == "+" || pk() == "-") { std::string o = t_[i_++]; l += " " + o + " " + T(); } return l; }
    std::string T() { std::string l = U(); for (;;) { std::string p = pk();
            if (p == "*") { ++i_; l += " \\cdot " + U(); } else if (p == "/") { ++i_; l = "\\frac{" + l + "}{" + U() + "}"; } else if (p == "%") { ++i_; l += " \\bmod " + U(); }
            else if (!p.empty() && (std::isalpha((unsigned char)p[0]) || p == "(")) l += " " + U(); else break; } return l; }
    std::string U() { if (pk() == "-") { ++i_; return "-" + U(); } if (pk() == "+") { ++i_; return U(); } return P(); }
    std::string strip(const std::string &s) const { const std::string a = "\\left(", b = "\\right)"; if (s.size() > a.size() + b.size() && s.compare(0, a.size(), a) == 0 && s.compare(s.size() - b.size(), b.size(), b) == 0) return s.substr(a.size(), s.size() - a.size() - b.size()); return s; }
    std::string P() { std::string b = Q(); if (pk() == "^") { ++i_; b += "^{" + strip(U()) + "}"; } return b; }
    std::string Q() { std::string n = A(); while (pk() == "!") { ++i_; n += "!"; } return n; }
    std::string A() {
        if (i_ >= t_.size()) return ""; std::string k = t_[i_++];
        if (std::isdigit((unsigned char)k[0]) || k[0] == '.') { size_t e = k.find_first_of("eE"); if (e == std::string::npos) return k; std::string ex = k.substr(e + 1); if (!ex.empty() && ex[0] == '+') ex = ex.substr(1); return k.substr(0, e) + " \\times 10^{" + ex + "}"; }
        if (k == "(") { std::string e = E(); if (pk() == ")") ++i_; return "\\left(" + e + "\\right)"; }
        if (std::isalpha((unsigned char)k[0]) || k[0] == '_') {
            if (pk() == "(") { ++i_; std::vector<std::string> a; if (pk() != ")") { a.push_back(E()); while (pk() == ",") { ++i_; a.push_back(E()); } } if (pk() == ")") ++i_;
                std::string x = a.empty() ? "" : a[0];
                if (k == "sqrt") return "\\sqrt{" + x + "}"; if (k == "cbrt") return "\\sqrt[3]{" + x + "}"; if (k == "abs") return "\\left|" + x + "\\right|"; if (k == "exp") return "e^{" + x + "}";
                std::string name = k == "asin" ? "\\arcsin" : k == "acos" ? "\\arccos" : k == "atan" ? "\\arctan" : (k == "sin" || k == "cos" || k == "tan" || k == "ln" || k == "log") ? "\\" + k : "\\operatorname{" + k + "}";
                std::string args; for (size_t j = 0; j < a.size(); ++j) args += (j ? ", " : "") + a[j]; return name + "\\left(" + args + "\\right)"; }
            if (k == "pi") return "\\pi"; if (k.size() == 1) return k; return "\\mathrm{" + k + "}"; }
        return k; }
};
inline std::string to_latex(const std::string &s) { return LatexConv(s).run(); }
}
