#include "expr.h"
#include <cmath>
#include <map>
#include <functional>
#include <algorithm>
#include <stdexcept>
#include <sstream>
#include <cctype>
#include <cstring>
namespace cc {
struct Node { char t; double v = 0; std::string n; std::vector<std::unique_ptr<Node>> k; };
using NP = std::unique_ptr<Node>;
std::string fmt(double v) {
    if (std::isnan(v)) return "undefined";
    if (std::isinf(v)) return v > 0 ? "∞" : "-∞";
    std::ostringstream o; o.precision(12); o << v; return o.str();
}
static const std::map<std::string, double> K = {{"pi",M_PI},{"e",M_E},{"g",9.80665},{"c",299792458.0},{"h",6.62607015e-34},
 {"kB",1.380649e-23},{"q",1.602176634e-19},{"eps0",8.8541878128e-12},{"NA",6.02214076e23},{"Rg",8.314462618}};
static double fact(double n){ if(n<0||n!=std::floor(n)||n>170) return NAN; double r=1; for(int i=2;i<=(int)n;i++) r*=i; return r; }
static double mean(const std::vector<double>&a){ double s=0; for(double v:a) s+=v; return s/a.size(); }
static double var(const std::vector<double>&a){ double m=mean(a),s=0; for(double v:a) s+=(v-m)*(v-m); return s/(a.size()-1); }
using Fn = std::function<double(const std::vector<double>&, bool)>;
static const std::map<std::string, Fn>& fns() {
    static std::map<std::string, Fn> m;
    if (m.empty()) {
        auto one=[&](const char*n,double(*f)(double)){ m[n]=[f](const std::vector<double>&a,bool){return f(a.at(0));}; };
        auto trig=[&](const char*n,double(*f)(double)){ m[n]=[f](const std::vector<double>&a,bool d){return f(d?a.at(0)*M_PI/180:a.at(0));}; };
        auto itrig=[&](const char*n,double(*f)(double)){ m[n]=[f](const std::vector<double>&a,bool d){double r=f(a.at(0));return d?r*180/M_PI:r;}; };
        trig("sin",std::sin);trig("cos",std::cos);trig("tan",std::tan);itrig("asin",std::asin);itrig("acos",std::acos);itrig("atan",std::atan);
        one("sqrt",std::sqrt);one("cbrt",std::cbrt);one("ln",std::log);one("log",std::log10);one("exp",std::exp);one("abs",std::fabs);
        one("floor",std::floor);one("erf",std::erf);one("ceil",std::ceil);one("round",std::round);one("fact",fact);
        m["pow"]=[](auto&a,bool){return std::pow(a.at(0),a.at(1));};
        m["nCr"]=[](auto&a,bool){return fact(a.at(0))/(fact(a.at(1))*fact(a.at(0)-a.at(1)));};
        m["nPr"]=[](auto&a,bool){return fact(a.at(0))/fact(a.at(0)-a.at(1));};
        m["sum"]=[](auto&a,bool){double s=0;for(double v:a)s+=v;return s;};
        m["mean"]=[](auto&a,bool){return mean(a);};
        m["var"]=[](auto&a,bool){return var(a);};
        m["stdev"]=[](auto&a,bool){return std::sqrt(var(a));};
        m["min"]=[](auto&a,bool){return *std::min_element(a.begin(),a.end());};
        m["max"]=[](auto&a,bool){return *std::max_element(a.begin(),a.end());};
        m["median"]=[](auto&a,bool){auto b=a;std::sort(b.begin(),b.end());size_t n=b.size();return n%2?b[n/2]:(b[n/2-1]+b[n/2])/2;};
    }
    return m;
}
namespace {
struct Parser {
    std::vector<std::string> t; size_t i = 0;
    explicit Parser(const std::string &s) {
        size_t p = 0;
        while (p < s.size()) {
            unsigned char c = s[p];
            if (std::isspace(c)) { p++; continue; }
            size_t b = p;
            if (std::isdigit(c) || c=='.') {
                while (p<s.size() && (std::isdigit((unsigned char)s[p])||s[p]=='.')) p++;
                if (p<s.size() && (s[p]=='e'||s[p]=='E') && p+1<s.size() && (std::isdigit((unsigned char)s[p+1])||((s[p+1]=='-'||s[p+1]=='+')&&p+2<s.size()&&std::isdigit((unsigned char)s[p+2])))) { p+=2; while (p<s.size()&&std::isdigit((unsigned char)s[p])) p++; }
            } else if (std::isalpha(c) || c=='_') { while (p<s.size() && (std::isalnum((unsigned char)s[p])||s[p]=='_')) p++; }
            else if (s.compare(p,2,"×")==0) { t.push_back("*"); p+=2; continue; }
            else if (s.compare(p,2,"÷")==0) { t.push_back("/"); p+=2; continue; }
            else if (s.compare(p,2,"π")==0) { t.push_back("pi"); p+=2; continue; }
            else if (s.compare(p,3,"−")==0) { t.push_back("-"); p+=3; continue; }
            else if (std::strchr("+-*/^%(),!", c)) p++;
            else throw std::runtime_error(std::string("Unexpected '")+s[p]+"'");
            t.push_back(s.substr(b, p-b));
        }
    }
    std::string pk() const { return i<t.size()? t[i] : ""; }
    NP mk(char ty, std::string n="", double v=0){ auto x=std::make_unique<Node>(); x->t=ty; x->n=n; x->v=v; return x; }
    NP bin(const std::string&o,NP l,NP r){ auto x=mk('b',o); x->k.push_back(std::move(l)); x->k.push_back(std::move(r)); return x; }
    void ex(const std::string&c){ if(pk()!=c) throw std::runtime_error("Expected '"+c+"'"); i++; }
    NP E(){ auto l=T(); while(pk()=="+"||pk()=="-"){ auto o=t[i++]; l=bin(o,std::move(l),T()); } return l; }
    NP T(){ auto l=U(); for(;;){ auto p=pk(); if(p=="*"||p=="/"||p=="%"){ i++; l=bin(p,std::move(l),U()); }
        else if(!p.empty() && (std::isalpha((unsigned char)p[0])||p=="(")) l=bin("*",std::move(l),U()); else break; } return l; }
    NP U(){ if(pk()=="-"){ i++; auto x=mk('u'); x->k.push_back(U()); return x; } if(pk()=="+"){ i++; return U(); } return P(); }
    NP P(){ auto b=Q(); if(pk()=="^"){ i++; return bin("^",std::move(b),U()); } return b; }
    NP Q(){ auto n=A(); while(pk()=="!"){ i++; auto f=mk('f',"fact"); f->k.push_back(std::move(n)); n=std::move(f); } return n; }
    NP A(){
        if(i>=t.size()) throw std::runtime_error("Unexpected end");
        std::string k=t[i++];
        if(std::isdigit((unsigned char)k[0])||k[0]=='.') return mk('n',"",std::stod(k));
        if(k=="("){ auto e=E(); ex(")"); return e; }
        if(std::isalpha((unsigned char)k[0])||k[0]=='_'){
            if(pk()=="("){ i++; auto f=mk('f',k); if(!fns().count(k)) throw std::runtime_error("Unknown function "+k);
                if(pk()!=")"){ do f->k.push_back(E()); while(pk()=="," && ++i); } ex(")"); return f; }
            return mk('v',k);
        }
        throw std::runtime_error("Unexpected '"+k+"'");
    }
};
double ev(const Node &n, const Ctx &c) {
    switch (n.t) {
    case 'n': return n.v;
    case 'v': { if(c.vars){ auto vi=c.vars->find(n.n); if(vi!=c.vars->end()) return vi->second; } if(n.n=="x")return c.x; if(n.n=="y")return c.y; if(n.n=="a")return c.a;
        auto it=K.find(n.n); if(it==K.end()) throw std::runtime_error("Unknown variable "+n.n); return it->second; }
    case 'u': return -ev(*n.k[0], c);
    case 'b': { double a=ev(*n.k[0],c), b=ev(*n.k[1],c), r; char o=n.n[0];
        r = o=='+'?a+b : o=='-'?a-b : o=='*'?a*b : o=='/'?a/b : o=='%'?std::fmod(a,b) : std::pow(a,b);
        if(c.steps) c.steps->push_back(fmt(a)+" "+n.n+" "+fmt(b)+" = "+fmt(r)); return r; }
    case 'f': { std::vector<double> a; for(auto &x:n.k) a.push_back(ev(*x,c)); double r;
        try { r=fns().at(n.n)(a,c.deg); } catch(std::out_of_range&){ throw std::runtime_error("Wrong argument count for "+n.n); }
        if(c.steps){ std::string s=n.n+"("; for(size_t i=0;i<a.size();i++) s+=(i?", ":"")+fmt(a[i]); c.steps->push_back(s+") = "+fmt(r)); } return r; }
    }
    return NAN;
}
}
namespace {
using Ser = std::vector<double>;
struct TayErr { std::string m; };
Ser smul(const Ser &a, const Ser &b) { size_t n = a.size(); Ser r(n, 0); for (size_t i = 0; i < n; ++i) for (size_t j = 0; i + j < n; ++j) r[i + j] += a[i] * b[j]; return r; }
Ser sdiv(const Ser &a, const Ser &b) {
    size_t n = a.size(), m = 0; while (m < n && std::fabs(b[m]) < 1e-300) ++m; if (m == n) throw TayErr{"Division by zero"};
    for (size_t i = 0; i < m; ++i) if (std::fabs(a[i]) > 1e-12) throw TayErr{"The function has a pole at the expansion point"};
    Ser aa(n, 0), bb(n, 0); for (size_t i = 0; i + m < n; ++i) { aa[i] = a[i + m]; bb[i] = b[i + m]; } Ser r(n, 0);
    for (size_t k = 0; k < n; ++k) { double s = aa[k]; for (size_t j = 1; j <= k; ++j) s -= bb[j] * r[k - j]; r[k] = s / bb[0]; } return r; }
Ser sexp(const Ser &a) { size_t n = a.size(); Ser r(n, 0); r[0] = std::exp(a[0]); for (size_t k = 1; k < n; ++k) { double s = 0; for (size_t j = 1; j <= k; ++j) s += j * a[j] * r[k - j]; r[k] = s / k; } return r; }
void scs(const Ser &a, Ser &s, Ser &c) { size_t n = a.size(); s.assign(n, 0); c.assign(n, 0); s[0] = std::sin(a[0]); c[0] = std::cos(a[0]);
    for (size_t k = 1; k < n; ++k) { double ss = 0, cc2 = 0; for (size_t j = 1; j <= k; ++j) { ss += j * a[j] * c[k - j]; cc2 += j * a[j] * s[k - j]; } s[k] = ss / k; c[k] = -cc2 / k; } }
Ser sln(const Ser &a) { if (a[0] <= 0) throw TayErr{"ln is not defined at the expansion point"}; size_t n = a.size(); Ser r(n, 0); r[0] = std::log(a[0]);
    for (size_t k = 1; k < n; ++k) { double s = 0; for (size_t j = 1; j < k; ++j) s += j * r[j] * a[k - j]; r[k] = (a[k] - s / k) / a[0]; } return r; }
Ser ssqrt(const Ser &a) { if (a[0] <= 0) throw TayErr{"sqrt is not smooth at the expansion point"}; size_t n = a.size(); Ser r(n, 0); r[0] = std::sqrt(a[0]);
    for (size_t k = 1; k < n; ++k) { double s = 0; for (size_t j = 1; j < k; ++j) s += r[j] * r[k - j]; r[k] = (a[k] - s) / (2 * r[0]); } return r; }
Ser spow(const Ser &a, const Ser &b) {
    bool constant = true; for (size_t i = 1; i < b.size(); ++i) if (b[i] != 0) constant = false;
    if (constant && b[0] == std::floor(b[0]) && std::fabs(b[0]) <= 64) { int e = int(std::fabs(b[0])); Ser r(a.size(), 0); r[0] = 1; for (int i = 0; i < e; ++i) r = smul(r, a); if (b[0] < 0) { Ser one(a.size(), 0); one[0] = 1; r = sdiv(one, r); } return r; }
    Ser l = sln(a); return sexp(smul(b, l)); }
Ser tev(const Node &n, const Ctx &c, double x0, size_t N) {
    Ser z(N, 0);
    switch (n.t) {
    case 'n': z[0] = n.v; return z;
    case 'v': { if (n.n == "x") { z[0] = x0; if (N > 1) z[1] = 1; return z; } double v; if (c.vars && c.vars->count(n.n)) v = c.vars->at(n.n); else if (n.n == "y") v = c.y; else if (n.n == "a") v = c.a;
        else { auto it = K.find(n.n); if (it == K.end()) throw TayErr{"Unknown variable " + n.n}; v = it->second; } z[0] = v; return z; }
    case 'u': { Ser a = tev(*n.k[0], c, x0, N); for (auto &x : a) x = -x; return a; }
    case 'b': { Ser a = tev(*n.k[0], c, x0, N), b = tev(*n.k[1], c, x0, N); char o = n.n[0];
        if (o == '+') { for (size_t i = 0; i < N; ++i) a[i] += b[i]; return a; } if (o == '-') { for (size_t i = 0; i < N; ++i) a[i] -= b[i]; return a; }
        if (o == '*') return smul(a, b); if (o == '/') return sdiv(a, b); if (o == '^') return spow(a, b); throw TayErr{"The % operator is not supported in a Taylor expansion"}; }
    case 'f': { std::vector<Ser> a; for (auto &x : n.k) a.push_back(tev(*x, c, x0, N)); const std::string &f = n.n; if (a.empty()) throw TayErr{"Missing argument"};
        if (f == "exp") return sexp(a[0]); if (f == "sin" || f == "cos") { Ser s, co; scs(a[0], s, co); return f == "sin" ? s : co; } if (f == "tan") { Ser s, co; scs(a[0], s, co); return sdiv(s, co); }
        if (f == "ln") return sln(a[0]); if (f == "log") { Ser r = sln(a[0]); for (auto &x : r) x /= std::log(10.0); return r; } if (f == "sqrt") return ssqrt(a[0]);
        if (f == "cbrt") { Ser l = sln(a[0]); for (auto &x : l) x /= 3; return sexp(l); } if (f == "pow" && a.size() == 2) return spow(a[0], a[1]); throw TayErr{"Taylor expansion does not support " + f + "()"}; }
    }
    return z; }
}
bool Expr::taylor(double x0, int order, std::vector<double> &coef, std::string *err) const {
    if (!root_) { if (err) *err = err_; return false; } if (order < 0 || order > 30) { if (err) *err = "Order must be between 0 and 30"; return false; }
    try { Ctx c; Ser s = tev(*root_, c, x0, size_t(order) + 9); coef.assign(s.begin(), s.begin() + order + 1); for (double v : coef) if (!std::isfinite(v)) throw TayErr{"The function is not smooth at that point"}; return true; }
    catch (TayErr &e) { if (err) *err = e.m; return false; } catch (std::exception &e) { if (err) *err = e.what(); return false; } }

Expr::Expr(const std::string &src) {
    try { Parser p(src); root_ = p.E(); if (p.i < p.t.size()) throw std::runtime_error("Unexpected '"+p.t[p.i]+"'"); }
    catch (std::exception &e) { err_ = e.what(); root_.reset(); }
}
Expr::~Expr() = default;
double Expr::eval(const Ctx &c, std::string *err) const {
    if (!root_) { if (err) *err = err_; return NAN; }
    try { return ev(*root_, c); } catch (std::exception &e) { if (err) *err = e.what(); return NAN; }
}
}
