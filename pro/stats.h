#pragma once
// Qt-free statistics helpers (t-tests via the regularised incomplete beta function).
#include <cmath>
#include <vector>
namespace cc {
inline double betacf(double a, double b, double x) {
    const int MAXIT = 300; const double EPS = 3e-14, FPMIN = 1e-300;
    double qab = a + b, qap = a + 1, qam = a - 1, c = 1, d = 1 - qab * x / qap; if (std::fabs(d) < FPMIN) d = FPMIN; d = 1 / d; double h = d;
    for (int m = 1; m <= MAXIT; ++m) { int m2 = 2 * m; double aa = m * (b - m) * x / ((qam + m2) * (a + m2));
        d = 1 + aa * d; if (std::fabs(d) < FPMIN) d = FPMIN; c = 1 + aa / c; if (std::fabs(c) < FPMIN) c = FPMIN; d = 1 / d; h *= d * c;
        aa = -(a + m) * (qab + m) * x / ((a + m2) * (qap + m2)); d = 1 + aa * d; if (std::fabs(d) < FPMIN) d = FPMIN; c = 1 + aa / c; if (std::fabs(c) < FPMIN) c = FPMIN; d = 1 / d;
        double del = d * c; h *= del; if (std::fabs(del - 1) < EPS) break; }
    return h;
}
inline double ibeta(double x, double a, double b) {
    if (x <= 0) return 0; if (x >= 1) return 1;
    double bt = std::exp(std::lgamma(a + b) - std::lgamma(a) - std::lgamma(b) + a * std::log(x) + b * std::log(1 - x));
    return x < (a + 1) / (a + b + 2) ? bt * betacf(a, b, x) / a : 1 - bt * betacf(b, a, 1 - x) / b;
}
inline double t_p_two_tailed(double t, double df) { return ibeta(df / (df + t * t), df / 2, 0.5); }
struct TTest { bool ok = false; double t = 0, df = 0, p = 0, diff = 0; };
inline void meanvar(const std::vector<double> &v, double &m, double &var) { m = 0; for (double x : v) m += x; m /= v.size(); var = 0; for (double x : v) var += (x - m) * (x - m); var /= (v.size() - 1); }
inline TTest ttest_one(const std::vector<double> &x, double mu0) {
    TTest r; if (x.size() < 2) return r; double m, v; meanvar(x, m, v); if (v <= 0) return r;
    r.t = (m - mu0) / std::sqrt(v / x.size()); r.df = x.size() - 1; r.p = t_p_two_tailed(r.t, r.df); r.diff = m - mu0; r.ok = true; return r; }
inline TTest ttest_welch(const std::vector<double> &x, const std::vector<double> &y) {
    TTest r; if (x.size() < 2 || y.size() < 2) return r; double m1, v1, m2, v2; meanvar(x, m1, v1); meanvar(y, m2, v2);
    double s1 = v1 / x.size(), s2 = v2 / y.size(); if (s1 + s2 <= 0) return r;
    r.t = (m1 - m2) / std::sqrt(s1 + s2); r.df = (s1 + s2) * (s1 + s2) / (s1 * s1 / (x.size() - 1) + s2 * s2 / (y.size() - 1)); r.p = t_p_two_tailed(r.t, r.df); r.diff = m1 - m2; r.ok = true; return r; }
}
