#pragma once
// Qt-free numerical methods built on the expression engine.
#include "expr.h"
#include "stats.h"
#include <algorithm>
#include <complex>
#include <map>
#include <cmath>
#include <random>
#include <utility>
#include <vector>
namespace cc {
inline double fx(const Expr &e, double x, double y = 0) { Ctx c; c.x = x; c.y = y; return e.eval(c); }
inline double root_bisect(const Expr &e, double lo, double hi) {
    double flo = fx(e, lo), fhi = fx(e, hi); if (!(flo * fhi <= 0)) return NAN; if (flo == 0) return lo; if (fhi == 0) return hi;
    for (int i = 0; i < 200; ++i) { double m = (lo + hi) / 2, fm = fx(e, m); if (fm == 0) return m; if (flo * fm < 0) { hi = m; } else { lo = m; flo = fm; } } return (lo + hi) / 2; }
inline double root_newton(const Expr &e, double x) {
    for (int i = 0; i < 100; ++i) { double f = fx(e, x), h = 1e-6 * std::max(1.0, std::fabs(x)), d = (fx(e, x + h) - fx(e, x - h)) / (2 * h); if (d == 0 || !std::isfinite(d)) return NAN;
        double nx = x - f / d; if (std::fabs(nx - x) < 1e-13 * std::max(1.0, std::fabs(nx))) return nx; x = nx; } return x; }
struct Limit { double left, right; bool exists; };
inline Limit limit_at(const Expr &e, double a) { double h = 1e-5, l = fx(e, a - h), r = fx(e, a + h), l2 = fx(e, a - h / 10), r2 = fx(e, a + h / 10);
    Limit L{l2, r2, false}; double tol = 1e-3 * std::max(1.0, std::fabs(l2)); L.exists = std::isfinite(l2) && std::isfinite(r2) && std::fabs(l2 - r2) < tol && std::fabs(l - l2) < tol && std::fabs(r - r2) < tol; return L; }
inline double lagrange(const std::vector<double> &xs, const std::vector<double> &ys, double x) {
    double s = 0; for (size_t i = 0; i < xs.size(); ++i) { double t = ys[i]; for (size_t j = 0; j < xs.size(); ++j) if (j != i) t *= (x - xs[j]) / (xs[i] - xs[j]); s += t; } return s; }
inline std::vector<std::pair<double, double>> rk4(const Expr &f, double x0, double y0, double x1, int n) {       // dy/dx = f(x, y)
    std::vector<std::pair<double, double>> o{{x0, y0}}; double h = (x1 - x0) / n, x = x0, y = y0;
    for (int i = 0; i < n; ++i) { double k1 = fx(f, x, y), k2 = fx(f, x + h / 2, y + h * k1 / 2), k3 = fx(f, x + h / 2, y + h * k2 / 2), k4 = fx(f, x + h, y + h * k3); y += h * (k1 + 2 * k2 + 2 * k3 + k4) / 6; x = x0 + (i + 1) * h; o.push_back({x, y}); }
    return o; }
inline void mc_integrate(const Expr &e, double a, double b, int n, unsigned seed, double &est, double &se) {
    std::mt19937 g(seed); std::uniform_real_distribution<double> u(a, b); double s = 0, s2 = 0; for (int i = 0; i < n; ++i) { double v = fx(e, u(g)); s += v; s2 += v * v; }
    double m = s / n, var = std::max(0.0, (s2 / n - m * m) * n / (n - 1)); est = (b - a) * m; se = (b - a) * std::sqrt(var / n); }
inline void bootstrap_mean_ci(const std::vector<double> &x, int B, unsigned seed, double &lo, double &hi) {
    std::mt19937 g(seed); std::uniform_int_distribution<size_t> u(0, x.size() - 1); std::vector<double> ms; for (int b = 0; b < B; ++b) { double s = 0; for (size_t i = 0; i < x.size(); ++i) s += x[u(g)]; ms.push_back(s / x.size()); }
    std::sort(ms.begin(), ms.end()); lo = ms[size_t(0.025 * (B - 1))]; hi = ms[size_t(0.975 * (B - 1))]; }
inline double gser(double a, double x) { double ap = a, sum = 1 / a, del = sum; for (int n = 0; n < 500; ++n) { ap += 1; del *= x / ap; sum += del; if (std::fabs(del) < std::fabs(sum) * 1e-15) break; } return sum * std::exp(-x + a * std::log(x) - std::lgamma(a)); }
inline double gcf(double a, double x) { const double F = 1e-300; double b = x + 1 - a, c = 1 / F, d = 1 / b, h = d;
    for (int i = 1; i <= 500; ++i) { double an = -i * (i - a); b += 2; d = an * d + b; if (std::fabs(d) < F) d = F; c = b + an / c; if (std::fabs(c) < F) c = F; d = 1 / d; double del = d * c; h *= del; if (std::fabs(del - 1) < 1e-15) break; }
    return std::exp(-x + a * std::log(x) - std::lgamma(a)) * h; }
inline double chi2_p(double chi2, double df) { double a = df / 2, x = chi2 / 2; if (x <= 0) return 1; return x < a + 1 ? 1 - gser(a, x) : gcf(a, x); }
struct Anova { bool ok = false; double F = 0, df1 = 0, df2 = 0, p = 0, ssb = 0, ssw = 0; };
inline Anova anova_oneway(const std::vector<std::vector<double>> &g) {
    Anova r; size_t k = g.size(), N = 0; double gs = 0; for (auto &v : g) { if (v.size() < 2) return r; N += v.size(); for (double x : v) gs += x; } if (k < 2 || N <= k) return r;
    double gm = gs / N; for (auto &v : g) { double m = 0; for (double x : v) m += x; m /= v.size(); r.ssb += v.size() * (m - gm) * (m - gm); for (double x : v) r.ssw += (x - m) * (x - m); }
    r.df1 = k - 1; r.df2 = N - k; if (r.ssw <= 0) return r; r.F = (r.ssb / r.df1) / (r.ssw / r.df2); r.p = ibeta(r.df2 / (r.df2 + r.df1 * r.F), r.df2 / 2, r.df1 / 2); r.ok = true; return r; }

// ---- linear algebra and regression
struct LU { bool ok = false; std::vector<std::vector<double>> L, U; std::vector<int> perm; int sign = 1; };
inline LU lu_decompose(std::vector<std::vector<double>> A) {                 // partial pivoting: P*A = L*U
    LU r; size_t n = A.size(); for (auto &row : A) if (row.size() != n) return r; r.L.assign(n, std::vector<double>(n, 0)); r.perm.resize(n); for (size_t i = 0; i < n; ++i) r.perm[i] = int(i);
    for (size_t k = 0; k < n; ++k) { size_t p = k; for (size_t i = k + 1; i < n; ++i) if (std::fabs(A[i][k]) > std::fabs(A[p][k])) p = i; if (std::fabs(A[p][k]) < 1e-14) return r;
        if (p != k) { std::swap(A[p], A[k]); std::swap(r.perm[p], r.perm[k]); std::swap(r.L[p], r.L[k]); r.sign = -r.sign; }
        for (size_t i = k + 1; i < n; ++i) { double f = A[i][k] / A[k][k]; r.L[i][k] = f; for (size_t j = k; j < n; ++j) A[i][j] -= f * A[k][j]; } }
    for (size_t i = 0; i < n; ++i) { r.L[i][i] = 1; for (size_t j = 0; j < i; ++j) A[i][j] = 0; } r.U = A; r.ok = true; return r; }
inline std::vector<double> solve_linear(const std::vector<std::vector<double>> &A, const std::vector<double> &b) {
    auto f = lu_decompose(A); size_t n = A.size(); if (!f.ok || b.size() != n) return {}; std::vector<double> y(n), x(n);
    for (size_t i = 0; i < n; ++i) { double s = b[f.perm[i]]; for (size_t j = 0; j < i; ++j) s -= f.L[i][j] * y[j]; y[i] = s; }
    for (int i = int(n) - 1; i >= 0; --i) { double s = y[i]; for (size_t j = i + 1; j < n; ++j) s -= f.U[i][j] * x[j]; x[i] = s / f.U[i][i]; } return x; }
struct Ols { bool ok = false; std::vector<double> beta; double r2 = 0; };
inline Ols ols(const std::vector<std::vector<double>> &xs, const std::vector<double> &y) {       // y = b0 + b1*x1 + b2*x2 + ...
    Ols r; size_t n = y.size(), k = xs.size() + 1; if (xs.empty() || n <= k) return r; for (auto &c : xs) if (c.size() != n) return r;
    std::vector<std::vector<double>> X(n, std::vector<double>(k, 1)); for (size_t i = 0; i < n; ++i) for (size_t j = 0; j + 1 < k; ++j) X[i][j + 1] = xs[j][i];
    std::vector<std::vector<double>> A(k, std::vector<double>(k, 0)); std::vector<double> b(k, 0);
    for (size_t i = 0; i < k; ++i) { for (size_t j = 0; j < k; ++j) for (size_t t = 0; t < n; ++t) A[i][j] += X[t][i] * X[t][j]; for (size_t t = 0; t < n; ++t) b[i] += X[t][i] * y[t]; }
    r.beta = solve_linear(A, b); if (r.beta.empty()) return r; double ym = 0; for (double v : y) ym += v; ym /= n, r.r2 = 0; double ssr = 0, sst = 0;
    for (size_t t = 0; t < n; ++t) { double yh = 0; for (size_t j = 0; j < k; ++j) yh += r.beta[j] * X[t][j]; ssr += (y[t] - yh) * (y[t] - yh); sst += (y[t] - ym) * (y[t] - ym); }
    if (sst <= 0) return r; r.r2 = 1 - ssr / sst; r.ok = true; return r; }
struct Corr { bool ok = false; double r = 0, t = 0, df = 0, p = 0; };
inline Corr corr_test(const std::vector<double> &x, const std::vector<double> &y) {
    Corr c; size_t n = x.size(); if (n < 3 || y.size() != n) return c; double mx = 0, my = 0; for (size_t i = 0; i < n; ++i) { mx += x[i]; my += y[i]; } mx /= n; my /= n;
    double sxy = 0, sxx = 0, syy = 0; for (size_t i = 0; i < n; ++i) { sxy += (x[i] - mx) * (y[i] - my); sxx += (x[i] - mx) * (x[i] - mx); syy += (y[i] - my) * (y[i] - my); } if (sxx <= 0 || syy <= 0) return c;
    c.r = sxy / std::sqrt(sxx * syy); c.df = double(n) - 2; double d = 1 - c.r * c.r; c.t = d > 0 ? c.r * std::sqrt(c.df / d) : INFINITY; c.p = d > 0 ? t_p_two_tailed(c.t, c.df) : 0; c.ok = true; return c; }
inline double z_p_two_tailed(double z) { return std::erfc(std::fabs(z) / std::sqrt(2.0)); }

// ---- polynomials (coefficients highest degree first), non-parametric and variance tests, outliers, XIRR, tax slabs
inline std::vector<std::complex<double>> poly_roots(std::vector<double> c) {                         // Durand-Kerner
    typedef std::complex<double> C; while (!c.empty() && c.front() == 0) c.erase(c.begin()); if (c.size() < 2) return {};
    size_t n = c.size() - 1; std::vector<C> a(c.begin(), c.end()), r(n); C lead = a[0]; for (auto &v : a) v /= lead; for (size_t i = 0; i < n; ++i) r[i] = std::pow(C(0.4, 0.9), double(i));
    for (int it = 0; it < 1000; ++it) { double worst = 0;
        for (size_t i = 0; i < n; ++i) { C p = a[0]; for (size_t k = 1; k <= n; ++k) p = p * r[i] + a[k]; C d = 1; for (size_t j = 0; j < n; ++j) if (j != i) d *= (r[i] - r[j]); C step = p / d; r[i] -= step; worst = std::max(worst, std::abs(step)); }
        if (worst < 1e-15) break; }
    for (auto &z : r) { if (std::fabs(z.imag()) < 1e-9) z = C(z.real(), 0); if (std::fabs(z.real()) < 1e-12) z = C(0, z.imag()); }
    std::sort(r.begin(), r.end(), [](const C &x, const C &y) { return x.real() != y.real() ? x.real() < y.real() : x.imag() < y.imag(); }); return r; }
inline Ols poly_fit(const std::vector<double> &x, const std::vector<double> &y, int deg) {
    std::vector<std::vector<double>> cols; for (int p = 1; p <= deg; ++p) { std::vector<double> c; for (double v : x) c.push_back(std::pow(v, p)); cols.push_back(c); } return ols(cols, y); }
struct MannWhitney { bool ok = false; double u1 = 0, u2 = 0, z = 0, p = 0; };
inline MannWhitney mann_whitney(const std::vector<double> &a, const std::vector<double> &b) {          // normal approximation, tie-corrected, continuity-corrected
    MannWhitney r; size_t n1 = a.size(), n2 = b.size(); if (n1 < 2 || n2 < 2) return r; std::vector<std::pair<double, int>> all; for (double v : a) all.push_back({v, 0}); for (double v : b) all.push_back({v, 1});
    std::sort(all.begin(), all.end()); double R1 = 0, tie = 0; size_t N = all.size();
    for (size_t i = 0; i < N;) { size_t j = i; while (j < N && all[j].first == all[i].first) ++j; double avg = (i + 1 + j) / 2.0, t = double(j - i); tie += t * t * t - t; for (size_t k = i; k < j; ++k) if (all[k].second == 0) R1 += avg; i = j; }
    r.u1 = R1 - n1 * (n1 + 1) / 2.0; r.u2 = double(n1 * n2) - r.u1; double sigma = std::sqrt(double(n1 * n2) / 12.0 * ((N + 1.0) - tie / (double(N) * (N - 1.0)))); if (sigma <= 0) return r;
    r.z = (std::max(r.u1, r.u2) - n1 * n2 / 2.0 - 0.5) / sigma; r.p = std::erfc(r.z / std::sqrt(2.0)); r.ok = true; return r; }
struct FTest { bool ok = false; double F = 0, df1 = 0, df2 = 0, p = 0; };
inline FTest f_test_variances(const std::vector<double> &x, const std::vector<double> &y) {
    FTest r; if (x.size() < 2 || y.size() < 2) return r; double m1, v1, m2, v2; meanvar(x, m1, v1); meanvar(y, m2, v2); if (v1 <= 0 || v2 <= 0) return r;
    r.F = v1 / v2; r.df1 = x.size() - 1; r.df2 = y.size() - 1; double up = ibeta(r.df2 / (r.df2 + r.df1 * r.F), r.df2 / 2, r.df1 / 2); r.p = 2 * std::min(up, 1 - up); r.ok = true; return r; }
inline double percentile_lin(std::vector<double> s, double q) { std::sort(s.begin(), s.end()); double i = q * (s.size() - 1); size_t lo = size_t(i); return lo + 1 < s.size() ? s[lo] + (i - lo) * (s[lo + 1] - s[lo]) : s[lo]; }
inline std::vector<double> outliers_iqr(const std::vector<double> &x, double k = 1.5) {
    std::vector<double> o; if (x.size() < 4) return o; double q1 = percentile_lin(x, 0.25), q3 = percentile_lin(x, 0.75), iqr = q3 - q1; for (double v : x) if (v < q1 - k * iqr || v > q3 + k * iqr) o.push_back(v); return o; }
inline double xirr(const std::vector<double> &cf, const std::vector<double> &days) {
    if (cf.size() != days.size() || cf.size() < 2) return NAN; auto npv = [&](double r) { double s = 0; for (size_t i = 0; i < cf.size(); ++i) s += cf[i] / std::pow(1 + r, days[i] / 365.0); return s; };
    double lo = -0.99, hi = 10; if (npv(lo) * npv(hi) > 0) return NAN; for (int i = 0; i < 300; ++i) { double m = (lo + hi) / 2; if (npv(lo) * npv(m) <= 0) hi = m; else lo = m; } return (lo + hi) / 2; }
inline double progressive_tax(double income, const std::vector<std::pair<double, double>> &slabs) {      // (upper limit, rate %) in ascending order
    double tax = 0, prev = 0; for (const auto &s : slabs) { if (income <= prev) break; double top = std::min(income, s.first); tax += (top - prev) * s.second / 100.0; prev = s.first; } return tax; }

// ---- matrices: characteristic polynomial (Faddeev-LeVerrier), eigenvalues, product; Wilcoxon signed-rank test
typedef std::vector<std::vector<double>> Mat;
inline Mat mat_mul(const Mat &A, const Mat &B) { if (A.empty() || B.empty() || A[0].size() != B.size()) return {}; Mat C(A.size(), std::vector<double>(B[0].size(), 0)); for (size_t i = 0; i < A.size(); ++i) for (size_t k = 0; k < B.size(); ++k) for (size_t j = 0; j < B[0].size(); ++j) C[i][j] += A[i][k] * B[k][j]; return C; }
inline std::vector<double> char_poly(const Mat &A) {            // coefficients of det(lambda*I - A), highest power first
    size_t n = A.size(); for (const auto &r : A) if (r.size() != n) return {}; if (n == 0) return {}; std::vector<double> c(n + 1, 0); c[n] = 1; Mat M(n, std::vector<double>(n, 0));
    for (size_t k = 1; k <= n; ++k) { Mat AM = mat_mul(A, M); M = AM; for (size_t i = 0; i < n; ++i) M[i][i] += c[n - k + 1]; Mat T = mat_mul(A, M); double tr = 0; for (size_t i = 0; i < n; ++i) tr += T[i][i]; c[n - k] = -tr / double(k); }
    std::vector<double> out(c.rbegin(), c.rend()); return out; }
inline std::vector<std::complex<double>> eigenvalues(const Mat &A) { auto p = char_poly(A); if (p.empty()) return {}; return poly_roots(p); }
struct Wilcoxon { bool ok = false; double w = 0, z = 0, p = 0; int n = 0; };
inline Wilcoxon wilcoxon_signed(const std::vector<double> &x, const std::vector<double> &y) {           // paired samples, zero differences dropped, tie-corrected normal approximation
    Wilcoxon r; if (x.size() != y.size()) return r; std::vector<double> d; for (size_t i = 0; i < x.size(); ++i) if (x[i] - y[i] != 0) d.push_back(x[i] - y[i]); size_t n = d.size(); if (n < 6) return r;
    std::vector<std::pair<double, int>> a; for (double v : d) a.push_back({std::fabs(v), v > 0 ? 1 : 0}); std::sort(a.begin(), a.end()); double wp = 0, wm = 0, tie = 0;
    for (size_t i = 0; i < n;) { size_t j = i; while (j < n && a[j].first == a[i].first) ++j; double avg = (i + 1 + j) / 2.0, t = double(j - i); tie += t * t * t - t; for (size_t k = i; k < j; ++k) (a[k].second ? wp : wm) += avg; i = j; }
    r.n = int(n); r.w = std::min(wp, wm); double mu = n * (n + 1) / 4.0, var = n * (n + 1.0) * (2.0 * n + 1) / 24.0 - tie / 48.0; if (var <= 0) return r; r.z = (r.w - mu) / std::sqrt(var); r.p = std::erfc(std::fabs(r.z) / std::sqrt(2.0)); r.ok = true; return r; }
}
