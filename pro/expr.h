#pragma once
// Qt-free expression engine: parse once, evaluate many times (graphing), optional step trace.
#include <string>
#include <vector>
#include <memory>
namespace cc {
struct Node;
struct Ctx { double x = 0, y = 0, a = 1; bool deg = false; std::vector<std::string>* steps = nullptr; };
class Expr {
public:
    explicit Expr(const std::string &src);   // sets error() on failure
    ~Expr();
    bool ok() const { return err_.empty(); }
    const std::string &error() const { return err_; }
    double eval(const Ctx &c, std::string *err = nullptr) const;
private:
    std::unique_ptr<Node> root_;
    std::string err_;
};
std::string fmt(double v);
}
