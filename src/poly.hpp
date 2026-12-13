#pragma once

#include <cstddef>
#include <initializer_list>
#include <utility>
#include <vector>

#include "gf256.hpp"

/*
    Polynomials over GF(256). Always trimmed.
*/

namespace gf256 {

	class Polynomial {
	public:
		Polynomial() = default;
		Polynomial(std::initializer_list<Element> coefficients) : coefficients_(coefficients) { trim(); }
		explicit Polynomial(std::vector<Element> coefficients) : coefficients_(std::move(coefficients)) { trim(); }

		static Polynomial monomial(unsigned exponent);

		template<class LocatorFn>
		static Polynomial locator(unsigned count, LocatorFn function);

		[[nodiscard]] int degree() const { return static_cast<int>(coefficients_.size()) - 1; }
		[[nodiscard]] bool zero() const { return coefficients_.empty(); }

		[[nodiscard]] Element at(int i) const {
			if (i < 0 || i > degree()) return 0;
			return coefficients_[static_cast<std::size_t>(i)];
		}

		Polynomial& operator+=(const Polynomial& other);
		Polynomial& operator*=(Element scalar);

		Polynomial& truncate(unsigned limit);

	private:
		void trim();

		std::vector<Element> coefficients_;
	};

	Polynomial operator*(const Polynomial& a, const Polynomial& b);

	std::pair<Polynomial, Polynomial> divmod(const Polynomial& a, const Polynomial& b);

	Element eval(const Polynomial& p, Element x);

	template<class LocatorFn>
	Polynomial Polynomial::locator(unsigned count, LocatorFn function) {
		Polynomial ret{ 1 };
		for (unsigned i = 0; i < count; ++i) {
			const Element loc = function(i);
			if (loc == 0) continue;
			ret.coefficients_.push_back(0);
			// ret *= (1 - loc*x), that is,
			// ret -= loc*x*ret
			for (std::size_t d = ret.coefficients_.size() - 1; d > 0; --d)
				ret.coefficients_[d] = add(ret.coefficients_[d], mul(ret.coefficients_[d - 1], loc));
		}
		ret.trim();
		return ret;
	}

}
