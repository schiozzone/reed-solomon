#pragma once

#include <cstddef>
#include <initializer_list>
#include <utility>
#include <vector>

#include "gf256.hpp"

/*
    Polynomials over GF(256). Always trimmed.
*/

class gfpolynomial {
public:
    gfpolynomial() = default;
    gfpolynomial(std::initializer_list<gf256::element> coefficients) : coefficients(coefficients) { trim(); }
    explicit gfpolynomial(std::vector<gf256::element> coefficients) : coefficients(std::move(coefficients)) { trim(); }

    static gfpolynomial monomial(unsigned degree);

    template <class LocatorFn>
    static gfpolynomial locator(unsigned count, LocatorFn function);

    [[nodiscard]] int degree() const { return static_cast<int>(coefficients.size()) - 1; }
    [[nodiscard]] bool zero() const { return coefficients.empty(); }

    [[nodiscard]] gf256::element at(int i) const {
        if (i < 0 || i > degree()) return 0;
        return coefficients[static_cast<std::size_t>(i)];
    }

    gfpolynomial& operator+=(const gfpolynomial& other);
    gfpolynomial& operator*=(gf256::element scalar);

    gfpolynomial& truncate(unsigned limit);

private:
    void trim();

    std::vector<gf256::element> coefficients;
};

gfpolynomial operator*(const gfpolynomial& a, const gfpolynomial& b);

std::pair<gfpolynomial, gfpolynomial> divmod(const gfpolynomial& a, const gfpolynomial& b);

gf256::element eval(const gfpolynomial& p, gf256::element x);

template <class LocatorFn>
gfpolynomial gfpolynomial::locator(unsigned count, LocatorFn function){
    gfpolynomial ret{1};
    for (unsigned i = 0; i < count; ++i) {
        const gf256::element loc = function(i);
        if (loc == 0) continue;
        ret.coefficients.push_back(0);
        // ret *= (1 - loc*x), that is,
		// ret -= loc*x*ret
        for (std::size_t d = ret.coefficients.size() - 1; d > 0; --d)
            ret.coefficients[d] = gf256::add(ret.coefficients[d], gf256::mul(ret.coefficients[d - 1], loc));
    }
    ret.trim();
    return ret;
}
