#include "poly.hpp"

#include <algorithm>
#include <utility>

namespace gf256 {

	Polynomial Polynomial::monomial(unsigned exponent) {
		std::vector<Element> coefficients(static_cast<std::size_t>(exponent) + 1, 0);
		coefficients.back() = 1;
		return Polynomial(std::move(coefficients));
	}

	Polynomial& Polynomial::operator+=(const Polynomial& other) {
		if (other.coefficients_.size() > this->coefficients_.size())
			this->coefficients_.resize(other.coefficients_.size(), 0);
		for (std::size_t i = 0; i < other.coefficients_.size(); i++)
			this->coefficients_[i] = add(
			    this->coefficients_[i], other.coefficients_[i]
			);
		trim();
		return *this;
	}

	Polynomial& Polynomial::operator*=(Element scalar) {
		if (scalar == 0) {
			this->coefficients_.clear();
			return *this;
		}
		for (auto& coefficient : this->coefficients_)
			coefficient = mul(coefficient, scalar);
		return *this;
	}

	Polynomial& Polynomial::truncate(unsigned limit) {
		if (limit < this->coefficients_.size()) this->coefficients_.resize(limit);
		trim();
		return *this;
	}

	void Polynomial::trim() {
		int remove = 0;
		int i = this->degree();
		while (i >= 0 && this->at(i) == 0) {
			++remove;
			--i;
		}
		if (remove != 0) this->coefficients_.erase(
			this->coefficients_.end() - remove,
			this->coefficients_.end()
		);
	}

	Polynomial operator*(const Polynomial& a, const Polynomial& b) {
		if (a.zero() || b.zero()) return {};
		const int maxdeg = a.degree() + b.degree();
		std::vector<Element> ret(static_cast<std::size_t>(maxdeg) + 1, 0U);
		for (int i = 0; i <= maxdeg; ++i) {
			Element qb = 0U;
			const int max_j = std::min(i, a.degree());
			const int min_j = std::max(0, i - b.degree());
			for (int j = min_j; j <= max_j; ++j) {
				const int k = i - j;
				qb = add(qb, mul(a.at(j), b.at(k)));
			}
			ret[static_cast<std::size_t>(i)] = qb;
		}
		return Polynomial(std::move(ret));
	}

	std::pair<Polynomial, Polynomial> divmod(const Polynomial& a, const Polynomial& b) {
		assert(!b.zero() && "division by zero");
		int i = a.degree() - b.degree();
		if (i < 0) return { Polynomial{}, a };

		std::vector<Element> r;
		for (int deg = 0; deg <= a.degree(); deg++) r.push_back(a.at(deg));
		std::vector<Element> q(static_cast<std::size_t>(i) + 1, 0U);
		const Element inv_b_max = inv(b.at(b.degree()));

		for (; i >= 0; --i) {
			const Element a_max = r.back();
			const auto u = static_cast<std::size_t>(i);
			q[u] = mul(a_max, inv_b_max);
			for (std::size_t j = 0; std::cmp_less(j, b.degree()); ++j)
				r[u + j] ^= mul(q[u], b.at(static_cast<int>(j)));
			r.erase(r.end() - 1);
		}
		return { Polynomial(std::move(q)), Polynomial(std::move(r)) };
	}

	Element eval(const Polynomial& p, Element x) {
		Element ret = p.at(p.degree());
		for (int i = p.degree() - 1; i >= 0; --i) {
			ret = add(
			    p.at(i),
			    mul(ret, x)
			);
		}
		return ret;
	}

}
