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
        one("floor",std::floor);one("ceil",std::ceil);one("round",std::round);one("fact",fact);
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
    case 'v': { if(n.n=="x")return c.x; if(n.n=="y")return c.y; if(n.n=="a")return c.a;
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
