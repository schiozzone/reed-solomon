#pragma once

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>

/*
    The Galois field of order 256 (q=2^8), hereby denoted GF(256), is constructed as a ring of residues of the polynomials over GF(2) modulo P(x), an irreducible polynomial of degree 8. The resulting field is isomorphic over the choice of P, so long as it is irreducible.
    The elements of the field will be the polynomials over GF(2) with a degree strictly less than 8, and the operations are the usual: Addition is performed coefficient-wise in GF(2) and multiplication (and division) are performed modulo P.
    The primitive polynomial used, P(x) = x^0 + x^2 + x^3 + x^4 + x^8, generates GF(256) and thus every element can be expressed as a polynomial over \xi modulo P(\xi). For example, \xi^100 (mod P(\xi)) = \xi^4 + \xi^0. The product of powers of \xi can be computed by adding the exponents modulo the multiplicative order of P, which is q-1.
    Then we can use exponents and logarithms to perform the multiplications. For example, (\xi^6 + \xi^5 + \xi^3 + \xi^1) (\xi^7 + \xi^5 + \xi^4 + \xi^3 + \xi^0) is \xi^40 * \xi^60 = exp(log(\xi^40)+log(\xi^60)) = \xi^100 (mod 255) = \xi^4 + \xi^0.
*/

namespace gf256 {

using element = std::uint8_t; // The bits represent the coefficients of the "polynomials over GF(2) with a degree strictly less than 8"

inline constexpr unsigned degree = 8;
inline constexpr unsigned field_size = 1U << degree;
inline constexpr unsigned multiplicative_order = field_size - 1;
inline constexpr std::uint16_t primitive_polynomial = 0x11D; // x^0 + x^2 + x^3 + x^4 + x^8

struct precomputed_tables {
    // exp : [0, 255] -> GF(256)
    // Stored twice to avoid modulo operation
    std::array<element, static_cast<size_t>(2) * multiplicative_order> exp{};
    // log : GF(256) \ {0} -> [0, 254]
    // log(0) |-> 255 (flag for undefined)
    std::array<element, field_size> log{};
    static constexpr element undefined_log = static_cast<element>(multiplicative_order);
};

constexpr precomputed_tables precompute_for_gf256() {
    constexpr auto order = static_cast<std::size_t>(multiplicative_order);
    static_assert(order <= static_cast<element>(-1), "i does not fit in element");
    precomputed_tables ret{};
    ret.log[0] = precomputed_tables::undefined_log;
    unsigned x = 1;
    for (std::size_t i = 0; i < order; i++) {
        ret.exp[i] = static_cast<element>(x);
        ret.log[x] = static_cast<element>(i);
        x <<= 1; // \xi^n * \xi
        if (static_cast<bool>(x & field_size)) {
            x ^= primitive_polynomial;
        }
    }
    for (std::size_t i = order; i < 2 * order; i++) {
        ret.exp[i] = ret.exp[i - order];
    }
    return ret;
}

inline constexpr precomputed_tables field = precompute_for_gf256();

constexpr element add(element x, element y) { return static_cast<element>(x ^ y); }
constexpr element sub(element x, element y) { return add(x, y); }

constexpr element mul(element x, element y) {
    if (0 == x || 0 == y) return 0;
    return field.exp[
        field.log[x] + field.log[y]
    ];
}

constexpr element inv(element x) {
    assert(x != 0 && "zero has no inverse");
    // log(x) \in [0, 254] => 255-log(x) \in [1, 255]
    return field.exp[
        multiplicative_order - field.log[x]
    ];
}

constexpr element div(element x, element y) { return mul(x, inv(y)); }

constexpr element exp(int i) {
    constexpr int order = static_cast<int>(multiplicative_order);
    return field.exp[order + i % order];
}

constexpr element pow(element x, int k) {
    if (x == 0) return k == 0 ? 1 : 0;
    const long long e = static_cast<long long>(field.log[x]) * k;
    return exp(static_cast<int>(e % static_cast<long long>(multiplicative_order)));
}

// log(0) = undef (~ 255)
constexpr element log(element x) { return field.log[x]; }

}
