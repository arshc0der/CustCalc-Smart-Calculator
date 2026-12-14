// Numerical regression tests for the Qt-free core. Build: see tests/run_tests.sh
#include "../pro/expr.h"
#include "../pro/stats.h"
#include "../pro/catalog.h"
#include "../pro/numerics.h"
#include "../pro/chem.h"
#include "../pro/latex.h"
#include "../pro/devtools.h"
#include "../pro/sync.h"
#include <cstdio>
#include <cstring>
#include <map>
#include <sstream>
static int fails = 0, checks = 0;
static void near(const char *name, double got, double want, double tol = 1e-9) { ++checks; double e = std::fabs(got - want) / (std::fabs(want) > 1 ? std::fabs(want) : 1); if (!(e <= tol)) { ++fails; std::printf("FAIL %s: got %.12g want %.12g\n", name, got, want); } }
static double ev(const char *s, bool deg = false, const std::map<std::string, double> *v = nullptr) { cc::Expr e(s); cc::Ctx c; c.deg = deg; c.vars = v; return e.ok() ? e.eval(c) : NAN; }
static std::vector<std::string> split(const std::string &s, char d) { std::vector<std::string> o; std::string t; std::stringstream ss(s); while (std::getline(ss, t, d)) o.push_back(t); return o; }
int main() {
    near("precedence", ev("2+3*4"), 14); near("parens", ev("(2+3)*4"), 20); near("right-assoc power", ev("2^3^2"), 512); near("unary minus", ev("-2^2"), -4);
    near("factorial", ev("5!"), 120); near("implicit mul", ev("2pi"), 6.283185307179586); near("sqrt", ev("sqrt(2)^2"), 2, 1e-12); near("deg sin", ev("sin(30)", true), 0.5, 1e-12);
    near("deg acos", ev("acos(0.5)", true), 60, 1e-12); near("mean", ev("mean(1,2,3,4)"), 2.5); near("median even", ev("median(1,9,3,5)"), 4); near("stdev", ev("stdev(2,4,4,4,5,5,7,9)"), 2.13808993529939, 1e-12);
    near("nCr", ev("nCr(52,5)"), 2598960); near("erf", ev("erf(1)"), 0.8427007929497149, 1e-12); near("sci notation", ev("1.5e3+1"), 1501);
    near("modulo", ev("10%3"), 1); near("constant g", ev("g"), 9.80665); { std::map<std::string, double> m{{"x", 7}}; near("vars override", ev("x*2", false, &m), 14); }
    ++checks; { cc::Expr e("3+"); if (e.ok()) { ++fails; std::puts("FAIL parse error not detected"); } }
    ++checks; { cc::Expr e("foo(2)"); if (e.ok()) { ++fails; std::puts("FAIL unknown function not detected"); } }
    ++checks; { cc::Expr e("2 $ 3"); if (e.ok()) { ++fails; std::puts("FAIL bad character not detected"); } }
    near("t crit df=10", cc::t_p_two_tailed(2.2281388519, 10), 0.05, 1e-6); near("t crit df=30", cc::t_p_two_tailed(2.0422724563, 30), 0.05, 1e-6); near("t=0", cc::t_p_two_tailed(0, 5), 1);
    { std::vector<double> x{5.1, 4.9, 5.6, 5.8, 6.0, 5.2, 5.5}; auto r = cc::ttest_one(x, 5.0); near("one-sample t", r.t, 2.9647317157, 1e-9); near("one-sample df", r.df, 6); near("one-sample p", r.p, 0.0251283934, 1e-7); }
    { std::vector<double> a{27.5, 21.0, 19.0, 23.6, 17.0, 17.9, 16.9, 20.1, 21.9, 22.6, 23.1, 19.6, 19.0, 21.7, 21.4}, b{27.1, 22.0, 20.8, 23.4, 23.4, 23.5, 25.8, 22.0, 24.8, 20.2, 21.9, 22.1, 22.9, 20.5, 24.4};
      auto r = cc::ttest_welch(a, b); near("welch t", r.t, -2.4553563983, 1e-9); near("welch df", r.df, 24.9885292902, 1e-9); near("welch p", r.p, 0.0213780015, 1e-7); }  // references: independent numerical integration in Python
    // every calculator in the Hub must evaluate to a finite number with its default inputs
    int calcs = 0, outs = 0;
    for (const char *e : CALC_CATALOG) { auto p = split(e, '|'); ++calcs; ++checks; if (p.size() != 4) { ++fails; std::printf("FAIL bad catalog entry: %s\n", e); continue; }
        std::map<std::string, double> m; for (auto &f : split(p[2], ',')) { auto c = f.find(':'), q = f.find('=', c); m[f.substr(c + 1, q - c - 1)] = std::stod(f.substr(q + 1)); }
        for (auto &o : split(p[3], ';')) { ++outs; ++checks; auto q = o.find('='); cc::Expr x(o.substr(q + 1)); cc::Ctx c; c.vars = &m; std::string er; double v = x.ok() ? x.eval(c, &er) : NAN;
            if (!x.ok() || !er.empty() || !std::isfinite(v)) { ++fails; std::printf("FAIL %s / %s\n", p[1].c_str(), o.substr(0, q).c_str()); } } }
    // reference values for key calculators
    { std::map<std::string, double> m{{"P", 1000000}, {"r", 8.5}, {"n", 240}}; near("EMI", ev("P*(r/1200)*(1+r/1200)^n/((1+r/1200)^n-1)", false, &m), 8678.2323336, 1e-9); }
    { std::map<std::string, double> m{{"w", 70}, {"h", 170}}; near("BMI", ev("w/(h/100)^2", false, &m), 24.2214532872, 1e-9); }
    { std::map<std::string, double> m{{"v0", 30}, {"th", 45}}; near("projectile range", ev("v0^2*sin(2*th*pi/180)/g", false, &m), 900 / 9.80665, 1e-9); }

    // ---- numerical methods
    { cc::Expr f("x^2-2"); near("bisect sqrt2", cc::root_bisect(f, 0, 2), 1.4142135623731, 1e-12); near("newton sqrt2", cc::root_newton(f, 1), 1.4142135623731, 1e-10); ++checks; if (!std::isnan(cc::root_bisect(f, 2, 3))) { ++fails; std::puts("FAIL bisect without sign change"); } }
    { cc::Expr f("sin(x)/x"); auto L = cc::limit_at(f, 0); near("limit sin(x)/x", L.right, 1, 1e-6); ++checks; if (!L.exists) { ++fails; std::puts("FAIL limit should exist"); }
      cc::Expr g("(x^2-1)/(x-1)"); near("limit removable", cc::limit_at(g, 1).left, 2, 1e-4); cc::Expr h("1/x"); ++checks; if (cc::limit_at(h, 0).exists) { ++fails; std::puts("FAIL 1/x limit must not exist"); } }
    { std::vector<double> xs{0, 1, 2}, ys{1, 3, 9}; near("lagrange quadratic", cc::lagrange(xs, ys, 3), 19, 1e-12); }           // the quadratic through (0,1),(1,3),(2,9) is y = 2x^2 + 1, so y(3) = 19
    { cc::Expr f("y"); auto p = cc::rk4(f, 0, 1, 1, 100); near("rk4 y'=y -> e", p.back().second, 2.718281828459045, 1e-8); cc::Expr g("x"); near("rk4 y'=x", cc::rk4(g, 0, 0, 2, 50).back().second, 2, 1e-12); }
    { cc::Expr f("x^2"); double est, se; cc::mc_integrate(f, 0, 1, 200000, 42, est, se); ++checks; if (std::fabs(est - 1.0 / 3) > 5 * se) { ++fails; std::printf("FAIL monte carlo est=%g se=%g\n", est, se); } }
    { std::vector<double> x{4.1, 5.0, 5.9, 4.7, 5.3, 6.2, 4.4, 5.6, 5.1, 4.9}; double m = 0; for (double v : x) m += v; m /= x.size(); double lo, hi; cc::bootstrap_mean_ci(x, 4000, 7, lo, hi); ++checks; if (!(lo < m && m < hi && hi - lo > 0.2 && hi - lo < 1.5)) { ++fails; std::printf("FAIL bootstrap ci %g..%g mean %g\n", lo, hi, m); } }
    { std::vector<std::vector<double>> g{{6, 8, 4, 5, 3, 4}, {8, 12, 9, 11, 6, 8}, {13, 9, 11, 8, 7, 12}}; auto a = cc::anova_oneway(g); near("anova F", a.F, 9.264705882352942, 1e-12); near("anova p", a.p, 0.0023987773, 1e-6); near("anova SSB", a.ssb, 84); near("anova SSW", a.ssw, 68); }
    near("F critical", cc::ibeta(12.0 / (12 + 2 * 3.885293835), 6, 1), 0.05, 1e-6);
    near("chi2 p df=3", cc::chi2_p(12.32, 3), 0.0063636300, 1e-6); near("chi2 crit df=2", cc::chi2_p(5.991464547, 2), 0.05, 1e-8); near("chi2 crit df=1", cc::chi2_p(3.841458821, 1), 0.05, 1e-8);
    // ---- chemistry
    near("H2O", cc::molar_mass(cc::parse_formula("H2O")), 18.015, 1e-9); near("glucose", cc::molar_mass(cc::parse_formula("C6H12O6")), 180.156, 1e-9); near("Ca(OH)2", cc::molar_mass(cc::parse_formula("Ca(OH)2")), 74.092, 1e-9);
    near("NaCl", cc::molar_mass(cc::parse_formula("NaCl")), 58.44, 1e-9); near("Al2(SO4)3", cc::molar_mass(cc::parse_formula("Al2(SO4)3")), 2 * 26.982 + 3 * (32.06 + 4 * 15.999), 1e-12);
    ++checks; { bool threw = false; try { cc::parse_formula("Xx2"); } catch (...) { threw = true; } if (!threw) { ++fails; std::puts("FAIL unknown element not detected"); } }
    ++checks; { bool threw = false; try { cc::parse_formula("Ca(OH2"); } catch (...) { threw = true; } if (!threw) { ++fails; std::puts("FAIL missing paren not detected"); } }
    auto bal = [&](const char *eq, std::vector<long long> want) { auto b = cc::balance_equation(eq); ++checks; if (!b.ok || b.coef != want) { ++fails; std::printf("FAIL balance %s (%s)\n", eq, b.error.c_str()); } };
    bal("H2 + O2 -> H2O", {2, 1, 2}); bal("Fe + O2 -> Fe2O3", {4, 3, 2}); bal("C3H8 + O2 -> CO2 + H2O", {1, 5, 3, 4}); bal("KMnO4 + HCl -> KCl + MnCl2 + H2O + Cl2", {2, 16, 2, 2, 8, 5}); bal("Al + HCl = AlCl3 + H2", {2, 6, 2, 3});
    ++checks; if (cc::balance_equation("H2 -> O2").ok) { ++fails; std::puts("FAIL impossible equation accepted"); }

    // ---- linear algebra / regression (references computed independently with exact fractions in Python)
    { std::vector<std::vector<double>> A{{2, 1, 1}, {4, -6, 0}, {-2, 7, 2}}; auto f = cc::lu_decompose(A); ++checks; if (!f.ok) { ++fails; std::puts("FAIL lu failed"); } else { double worst = 0;
        for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) { double s = 0; for (int k = 0; k < 3; ++k) s += f.L[i][k] * f.U[k][j]; worst = std::max(worst, std::fabs(s - A[f.perm[i]][j])); } near("LU residual", worst, 0, 1e-12);
        double det = f.sign; for (int i = 0; i < 3; ++i) det *= f.U[i][i]; near("LU determinant", det, -16, 1e-12); }
      auto x = cc::solve_linear(A, {5, -2, 9}); ++checks; if (x.size() != 3) { ++fails; std::puts("FAIL solve size"); } else { near("solve x", x[0], 1, 1e-12); near("solve y", x[1], 1, 1e-12); near("solve z", x[2], 2, 1e-12); }
      ++checks; if (cc::lu_decompose({{1, 2}, {2, 4}}).ok) { ++fails; std::puts("FAIL singular matrix accepted"); } }
    { auto r = cc::ols({{1, 2, 3, 4, 5, 6}, {2, 1, 4, 3, 6, 5}}, {3, 4, 8, 9, 14, 13}); ++checks; if (!r.ok) { ++fails; std::puts("FAIL ols"); } else { near("ols b0", r.beta[0], -0.25, 1e-12); near("ols b1", r.beta[1], 1.4166666666666667, 1e-12); near("ols b2", r.beta[2], 1.0833333333333333, 1e-12); near("ols R2", r.r2, 0.986863711001642, 1e-12); } }
    { std::vector<double> x{1, 2, 3, 4, 5, 6, 7, 8}, y{2.1, 3.9, 6.2, 7.8, 10.1, 12.2, 13.8, 16.1}; auto c = cc::corr_test(x, y); near("corr r", c.r, 0.9994194747958132, 1e-12); near("corr t", c.t, 71.85565196160536, 1e-9); near("corr p (relative)", c.p / 4.888933612552492e-10, 1, 1e-3); }
    near("z p", cc::z_p_two_tailed(2), 0.04550026389635844, 1e-12);
    // ---- LaTeX export
    auto tex = [&](const char *in, const char *want) { std::string got = cc::to_latex(in); ++checks; if (got != want) { ++fails; std::printf("FAIL latex %s: got [%s] want [%s]\n", in, got.c_str(), want); } };
    tex("x^2+1", "x^{2} + 1"); tex("sqrt(x)/2", "\\frac{\\sqrt{x}}{2}"); tex("2*pi*r", "2 \\cdot \\pi \\cdot r"); tex("sin(x)^2", "\\sin\\left(x\\right)^{2}"); tex("a/b/c", "\\frac{\\frac{a}{b}}{c}");
    tex("1.5e3", "1.5 \\times 10^{3}"); tex("2^(n+1)", "2^{n + 1}"); tex("5!", "5!"); tex("(a+b)/c", "\\frac{\\left(a + b\\right)}{c}"); tex("mean(1,2,3)", "\\operatorname{mean}\\left(1, 2, 3\\right)"); tex("ans*2", "\\mathrm{ans} \\cdot 2");

    // ---- polynomials, tests, outliers, finance (references from independent Python code)
    { auto r = cc::poly_roots({1, -6, 11, -6}); ++checks; if (r.size() != 3) { ++fails; std::puts("FAIL poly size"); } else { near("root 1", r[0].real(), 1, 1e-9); near("root 2", r[1].real(), 2, 1e-9); near("root 3", r[2].real(), 3, 1e-9); }
      auto c = cc::poly_roots({1, 0, 1}); ++checks; if (c.size() != 2 || std::fabs(c[0].imag() + 1) > 1e-9 || std::fabs(c[1].imag() - 1) > 1e-9) { ++fails; std::puts("FAIL complex roots of x^2+1"); }
      auto q = cc::poly_roots({2, -4, -6}); near("quadratic root", q[1].real(), 3, 1e-9); near("quadratic root", q[0].real(), -1, 1e-9); }
    { auto f = cc::poly_fit({0, 1, 2, 3, 4}, {1, 3, 9, 19, 33}, 2); ++checks; if (!f.ok) { ++fails; std::puts("FAIL poly_fit"); } else { near("fit c0", f.beta[0], 1, 1e-9); near("fit c1", f.beta[1], 0, 1e-9); near("fit c2", f.beta[2], 2, 1e-9); } }
    { std::vector<double> a{1.83, 0.50, 1.62, 2.48, 1.68, 1.88, 1.55, 3.06, 1.30}, b{0.878, 0.647, 0.598, 2.05, 1.06, 1.29, 1.06, 3.14, 1.29}; auto m = cc::mann_whitney(a, b); near("MW U1", m.u1, 58, 1e-12); near("MW U2", m.u2, 23, 1e-12); near("MW z", m.z, 1.502688234205555, 1e-9); near("MW p", m.p, 0.13291945818531886, 1e-9); }
    { std::vector<double> x{20.7, 21.5, 19.8, 22.9, 20.1, 23.4, 21.0, 19.5}, y{20.9, 21.1, 20.8, 21.4, 21.0, 20.6, 21.2}; auto f = cc::f_test_variances(x, y); near("F ratio", f.F, 28.793367346938904, 1e-9); near("F p (relative)", f.p / 0.0006604087964725104, 1, 1e-4); }
    { auto o = cc::outliers_iqr({1, 2, 3, 4, 5, 100}); ++checks; if (o.size() != 1 || o[0] != 100) { ++fails; std::puts("FAIL outlier detection"); } ++checks; if (!cc::outliers_iqr({4, 5, 5, 6, 6, 7}).empty()) { ++fails; std::puts("FAIL false outlier"); } }
    near("XIRR simple", cc::xirr({-1000, 1100}, {0, 365}), 0.1, 1e-9); near("XIRR multi", cc::xirr({-1000, 500, 700}, {0, 180, 365}), 0.26276195812340675, 1e-9); ++checks; if (!std::isnan(cc::xirr({100, 200}, {0, 365}))) { ++fails; std::puts("FAIL xirr without sign change"); }
    near("tax slabs", cc::progressive_tax(1200000, {{250000, 0}, {500000, 5}, {1000000, 20}, {1e18, 30}}), 172500, 1e-12); near("tax inside slab", cc::progressive_tax(300000, {{250000, 0}, {500000, 5}, {1e18, 30}}), 2500, 1e-12);
    { auto b = cc::balance_equation("H2 + O2 -> H2O"); auto s = cc::stoichiometry(b, {4, 32}); ++checks; if (!s.ok || s.limiting != "H2") { ++fails; std::puts("FAIL limiting reagent"); } else { near("stoich extent", s.extent, 0.9920634920634921, 1e-12); near("stoich water", s.productGrams[0], 35.74404761904762, 1e-12); } }
    // ---- developer utilities
    ++checks; if (cc::crc32("123456789") != 0xCBF43926u) { ++fails; std::puts("FAIL crc32 check value"); } ++checks; if (cc::crc32("The quick brown fox jumps over the lazy dog") != 0x414FA339u) { ++fails; std::puts("FAIL crc32 fox"); }
    ++checks; if (cc::adler32("Wikipedia") != 0x11E60398u) { ++fails; std::puts("FAIL adler32 wikipedia"); } ++checks; if (cc::adler32("The quick brown fox") != 0x452E0714u) { ++fails; std::puts("FAIL adler32 fox"); }
    ++checks; if (cc::chmod_symbolic(0755) != "rwxr-xr-x" || cc::chmod_symbolic(0644) != "rw-r--r--" || cc::chmod_symbolic(0) != "---------") { ++fails; std::puts("FAIL chmod symbolic"); } ++checks; if (cc::chmod_octal("rwxr-xr-x") != 0755 || cc::chmod_octal("rwxrwxrwx") != 0777 || cc::chmod_octal("rwq------") != -1) { ++fails; std::puts("FAIL chmod octal"); }
    { double h, s, l; cc::rgb_to_hsl(255, 128, 0, h, s, l); near("hsl h", h, 30.117647058823529, 1e-9); near("hsl s", s, 1, 1e-12); near("hsl l", l, 0.5, 1e-12); cc::rgb_to_hsl(0, 0, 255, h, s, l); near("blue hue", h, 240, 1e-12); }

    // ---- backup / sync helpers
    { auto m = cc::merge_lists({"a", "b", "c"}, {"c", "d", "a", "e"}, 100); ++checks; if (m != std::vector<std::string>{"a", "b", "c", "d", "e"}) { ++fails; std::puts("FAIL merge_lists order/dedupe"); }
      auto lim = cc::merge_lists({"1", "2"}, {"3", "4", "5"}, 3); ++checks; if (lim != std::vector<std::string>{"1", "2", "3"}) { ++fails; std::puts("FAIL merge_lists limit"); }
      ++checks; if (!cc::merge_lists({}, {}, 5).empty()) { ++fails; std::puts("FAIL merge_lists empty"); } }
    { auto sn = [&](const char *in, const char *want) { ++checks; std::string g = cc::sanitize_name(in); if (g != want) { ++fails; std::printf("FAIL sanitize [%s] -> [%s] want [%s]\n", in, g.c_str(), want); } };
      sn("My Project-1_final", "My Project-1_final"); sn("../../etc/passwd", "etcpasswd"); sn("..\\..\\Windows\\x", "Windowsx"); sn("   spaced   ", "spaced"); sn("a/b\\c:d", "abcd"); sn("///", ""); ++checks; if (cc::sanitize_name(std::string(200, 'a')).size() != 64) { ++fails; std::puts("FAIL sanitize length cap"); } }

    // ---- Taylor series (exact truncated power-series arithmetic), eigenvalues, matrix product, Wilcoxon
    auto tay = [&](const char *f, double x0, int ord) { cc::Expr e(f); std::vector<double> c; std::string er; ++checks; if (!e.taylor(x0, ord, c, &er)) { ++fails; std::printf("FAIL taylor %s: %s\n", f, er.c_str()); c.assign(ord + 1, NAN); } return c; };
    { auto c = tay("exp(x)", 0, 8); double f = 1; for (int k = 0; k <= 8; ++k) { if (k) f *= k; near("exp series", c[k], 1 / f, 1e-12); } }
    { auto c = tay("sin(x)", 0, 7); near("sin c1", c[1], 1, 1e-12); near("sin c2", c[2], 0, 1e-12); near("sin c3", c[3], -1.0 / 6, 1e-12); near("sin c5", c[5], 1.0 / 120, 1e-12); near("sin c7", c[7], -1.0 / 5040, 1e-12); }
    { auto c = tay("1/(1-x)", 0, 6); for (int k = 0; k <= 6; ++k) near("geometric series", c[k], 1, 1e-12); }
    { auto c = tay("ln(1+x)", 0, 5); near("ln c1", c[1], 1, 1e-12); near("ln c2", c[2], -0.5, 1e-12); near("ln c3", c[3], 1.0 / 3, 1e-12); near("ln c5", c[5], 0.2, 1e-12); }
    { auto c = tay("sqrt(1+x)", 0, 4); near("sqrt c1", c[1], 0.5, 1e-12); near("sqrt c2", c[2], -0.125, 1e-12); near("sqrt c3", c[3], 0.0625, 1e-12); }
    { auto c = tay("x^3-2*x", 1, 4); near("poly c0", c[0], -1, 1e-12); near("poly c1", c[1], 1, 1e-12); near("poly c2", c[2], 3, 1e-12); near("poly c3", c[3], 1, 1e-12); near("poly c4", c[4], 0, 1e-12); }
    { auto c = tay("sin(x)/x", 0, 4); near("sinc c0", c[0], 1, 1e-12); near("sinc c2", c[2], -1.0 / 6, 1e-12); near("sinc c4", c[4], 1.0 / 120, 1e-12); }
    { auto c = tay("exp(sin(x))", 0, 4); near("exp(sin) c1", c[1], 1, 1e-12); near("exp(sin) c2", c[2], 0.5, 1e-12); near("exp(sin) c3", c[3], 0, 1e-12); near("exp(sin) c4", c[4], -0.125, 1e-12); }
    { auto c = tay("tan(x)", 0, 5); near("tan c1", c[1], 1, 1e-12); near("tan c3", c[3], 1.0 / 3, 1e-12); near("tan c5", c[5], 2.0 / 15, 1e-12); }
    { auto c = tay("2^x", 0, 3); near("2^x c1", c[1], std::log(2.0), 1e-12); near("2^x c2", c[2], std::log(2.0) * std::log(2.0) / 2, 1e-12); }
    { cc::Expr e1("ln(x)"), e2("1/x"); std::vector<double> c; std::string er; ++checks; if (e1.taylor(0, 3, c, &er)) { ++fails; std::puts("FAIL ln(x) at 0 accepted"); } ++checks; if (e2.taylor(0, 3, c, &er)) { ++fails; std::puts("FAIL 1/x at 0 accepted"); } }
    { cc::Expr e("sin(x)"); std::vector<double> c; e.taylor(1.0, 12, c); double x = 1.3, p = 0; for (int k = 12; k >= 0; --k) p = p * (x - 1.0) + c[k]; near("taylor sin about 1 at 1.3", p, std::sin(1.3), 1e-9); }
    { auto ev2 = [&](cc::Mat A) { return cc::eigenvalues(A); }; auto e = ev2({{4, 1}, {2, 3}}); ++checks; if (e.size() != 2) { ++fails; std::puts("FAIL eig size"); } else { near("eig 2", e[0].real(), 2, 1e-9); near("eig 5", e[1].real(), 5, 1e-9); }
      auto r = ev2({{0, -1}, {1, 0}}); ++checks; if (r.size() != 2 || std::fabs(r[0].imag() + 1) > 1e-9 || std::fabs(r[1].imag() - 1) > 1e-9) { ++fails; std::puts("FAIL complex eigenvalues"); }
      auto t3 = ev2({{2, 0, 0}, {1, 3, 0}, {4, 5, 6}}); ++checks; if (t3.size() != 3) { ++fails; std::puts("FAIL eig3"); } else { near("tri eig 1", t3[0].real(), 2, 1e-8); near("tri eig 2", t3[1].real(), 3, 1e-8); near("tri eig 3", t3[2].real(), 6, 1e-8); }
      auto s3 = ev2({{2, -1, 0}, {-1, 2, -1}, {0, -1, 2}}); ++checks; if (s3.size() != 3) { ++fails; std::puts("FAIL eig sym"); } else { near("sym eig 1", s3[0].real(), 2 - std::sqrt(2.0), 1e-8); near("sym eig 2", s3[1].real(), 2, 1e-8); near("sym eig 3", s3[2].real(), 2 + std::sqrt(2.0), 1e-8); } }
    { auto P = cc::mat_mul({{1, 2}, {3, 4}}, {{5, 6}, {7, 8}}); ++checks; if (P.size() != 2 || P[0][0] != 19 || P[0][1] != 22 || P[1][0] != 43 || P[1][1] != 50) { ++fails; std::puts("FAIL matrix product"); } ++checks; if (!cc::mat_mul({{1, 2}}, {{1, 2}}).empty()) { ++fails; std::puts("FAIL mismatched product accepted"); } }
    { auto w = cc::wilcoxon_signed({125, 115, 130, 140, 140, 115, 140, 125, 140, 135}, {110, 122, 125, 120, 140, 124, 123, 137, 135, 145}); ++checks; if (!w.ok) { ++fails; std::puts("FAIL wilcoxon"); } else { near("wilcoxon n", w.n, 9, 1e-12); near("wilcoxon W", w.w, 18.0, 1e-12); near("wilcoxon z", w.z, -0.533582250055877, 1e-9); near("wilcoxon p", w.p, 0.5936305914425295, 1e-9); } }
    std::printf("%d checks, %d calculators (%d outputs), %d failures\n", checks, calcs, outs, fails); return fails ? 1 : 0;
}
