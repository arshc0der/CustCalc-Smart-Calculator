#pragma once
// Qt-free chemistry helpers: molar mass from a formula, and equation balancing by exact rational nullspace.
#include <cctype>
#include <cstdlib>
#include <map>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>
namespace cc {
inline const std::map<std::string, double> &atomic_mass() {
    static const std::map<std::string, double> m = {{"H",1.008},{"He",4.0026},{"Li",6.94},{"Be",9.0122},{"B",10.81},{"C",12.011},{"N",14.007},{"O",15.999},{"F",18.998},{"Ne",20.180},{"Na",22.990},{"Mg",24.305},
        {"Al",26.982},{"Si",28.085},{"P",30.974},{"S",32.06},{"Cl",35.45},{"Ar",39.948},{"K",39.098},{"Ca",40.078},{"Ti",47.867},{"Cr",51.996},{"Mn",54.938},{"Fe",55.845},{"Co",58.933},{"Ni",58.693},
        {"Cu",63.546},{"Zn",65.38},{"Br",79.904},{"Ag",107.87},{"Sn",118.71},{"I",126.90},{"Ba",137.33},{"Au",196.97},{"Hg",200.59},{"Pb",207.2},{"U",238.03}};
    return m; }
inline long long read_count(const std::string &s, size_t &i) { if (i >= s.size() || !std::isdigit((unsigned char)s[i])) return 1; long long n = 0; while (i < s.size() && std::isdigit((unsigned char)s[i])) n = n * 10 + (s[i++] - '0'); return n; }
inline std::map<std::string, long long> parse_group(const std::string &s, size_t &i, bool inner) {
    std::map<std::string, long long> out;
    while (i < s.size()) { char c = s[i];
        if (c == '(') { ++i; auto sub = parse_group(s, i, true); if (i >= s.size() || s[i] != ')') throw std::runtime_error("Missing )"); ++i; long long n = read_count(s, i); for (auto &p : sub) out[p.first] += p.second * n; }
        else if (c == ')') { if (!inner) throw std::runtime_error("Unexpected )"); return out; }
        else if (std::isupper((unsigned char)c)) { std::string el(1, c); ++i; while (i < s.size() && std::islower((unsigned char)s[i])) el += s[i++]; if (!atomic_mass().count(el)) throw std::runtime_error("Unknown element " + el); out[el] += read_count(s, i); }
        else throw std::runtime_error(std::string("Unexpected '") + c + "'"); }
    if (inner) throw std::runtime_error("Missing )"); return out; }
inline std::map<std::string, long long> parse_formula(const std::string &f) { size_t i = 0; return parse_group(f, i, false); }
inline double molar_mass(const std::map<std::string, long long> &c) { double m = 0; for (auto &p : c) m += atomic_mass().at(p.first) * p.second; return m; }
struct Frac { long long n = 0, d = 1; Frac() = default; Frac(long long a, long long b = 1) { if (b < 0) { a = -a; b = -b; } long long g = std::gcd(std::llabs(a), b); if (g == 0) g = 1; n = a / g; d = b / g; } };
inline Frac operator-(Frac a, Frac b) { return Frac(a.n * b.d - b.n * a.d, a.d * b.d); }
inline Frac operator*(Frac a, Frac b) { return Frac(a.n * b.n, a.d * b.d); }
inline Frac operator/(Frac a, Frac b) { return Frac(a.n * b.d, a.d * b.n); }
struct Balanced { bool ok = false; std::string error; std::vector<std::string> species; size_t nLeft = 0; std::vector<long long> coef; };
inline std::string trim(const std::string &s) { std::string o; for (char c : s) if (!std::isspace((unsigned char)c)) o += c; return o; }
inline Balanced balance_equation(const std::string &eq) {
    Balanced r; size_t pos = eq.find("->"), len = 2; if (pos == std::string::npos) { pos = eq.find('='); len = 1; } if (pos == std::string::npos) { r.error = "Write the reaction like  H2 + O2 -> H2O"; return r; }
    auto split = [](const std::string &s) { std::vector<std::string> o; std::string t; for (char c : s) { if (c == '+') { o.push_back(trim(t)); t.clear(); } else t += c; } o.push_back(trim(t)); return o; };
    auto L = split(eq.substr(0, pos)), R = split(eq.substr(pos + len)); r.nLeft = L.size(); r.species = L; r.species.insert(r.species.end(), R.begin(), R.end());
    std::vector<std::map<std::string, long long>> comp; std::map<std::string, int> elems;
    try { for (auto &sp : r.species) { if (sp.empty()) { r.error = "Empty species"; return r; } comp.push_back(parse_formula(sp)); for (auto &p : comp.back()) elems[p.first] = 0; } } catch (std::exception &e) { r.error = e.what(); return r; }
    size_t rows = elems.size(), cols = r.species.size(); std::vector<std::vector<Frac>> M(rows, std::vector<Frac>(cols)); size_t ri = 0;
    for (auto &el : elems) { for (size_t c = 0; c < cols; ++c) { auto it = comp[c].find(el.first); long long n = it == comp[c].end() ? 0 : it->second; M[ri][c] = Frac(c < r.nLeft ? n : -n); } ++ri; }
    std::vector<size_t> piv; size_t row = 0;
    for (size_t c = 0; c < cols && row < rows; ++c) { size_t p = row; while (p < rows && M[p][c].n == 0) ++p; if (p == rows) continue; std::swap(M[p], M[row]); Frac d = M[row][c]; for (auto &x : M[row]) x = x / d;
        for (size_t i = 0; i < rows; ++i) if (i != row && M[i][c].n != 0) { Frac f = M[i][c]; for (size_t j = 0; j < cols; ++j) M[i][j] = M[i][j] - f * M[row][j]; } piv.push_back(c); ++row; }
    std::vector<size_t> freec; for (size_t c = 0; c < cols; ++c) if (std::find(piv.begin(), piv.end(), c) == piv.end()) freec.push_back(c);
    if (freec.size() != 1) { r.error = freec.empty() ? "These species cannot be balanced (only the trivial solution exists)" : "Several independent solutions exist; check the equation"; return r; }
    std::vector<Frac> x(cols); x[freec[0]] = Frac(1); for (size_t i = 0; i < piv.size(); ++i) x[piv[i]] = Frac(0) - M[i][freec[0]];
    long long l = 1; for (auto &f : x) l = l / std::gcd(l, f.d) * f.d; std::vector<long long> c(cols); long long g = 0; for (size_t i = 0; i < cols; ++i) { c[i] = x[i].n * (l / x[i].d); g = std::gcd(g, std::llabs(c[i])); }
    for (auto &v : c) { v /= g ? g : 1; if (v <= 0) { r.error = "No all-positive integer solution (check the equation)"; return r; } } r.coef = c; r.ok = true; return r; }

struct Stoich { bool ok = false; std::string error, limiting; double extent = 0; std::vector<std::string> products; std::vector<double> productGrams; };
inline Stoich stoichiometry(const Balanced &b, const std::vector<double> &gramsReactants) {          // limiting reagent and theoretical yield
    Stoich s; if (!b.ok) { s.error = b.error; return s; } if (gramsReactants.size() != b.nLeft) { s.error = "Enter one mass (in grams) for each reactant"; return s; }
    double ext = 1e300; std::vector<double> M(b.species.size()); try { for (size_t i = 0; i < M.size(); ++i) M[i] = molar_mass(parse_formula(b.species[i])); } catch (std::exception &e) { s.error = e.what(); return s; }
    for (size_t i = 0; i < b.nLeft; ++i) { double e = gramsReactants[i] / M[i] / b.coef[i]; if (e < ext) { ext = e; s.limiting = b.species[i]; } }
    s.extent = ext; for (size_t i = b.nLeft; i < b.species.size(); ++i) { s.products.push_back(b.species[i]); s.productGrams.push_back(ext * b.coef[i] * M[i]); } s.ok = true; return s; }
}
