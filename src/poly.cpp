#include "poly.hpp"

#include <algorithm>

gfpolynomial gfpolynomial::monomial(unsigned degree) {
	std::vector<gf256::element> coefficients(static_cast<std::size_t>(degree) + 1, 0);
	coefficients.back() = 1;
	return gfpolynomial(std::move(coefficients));
}

gfpolynomial& gfpolynomial::operator+=(const gfpolynomial& other) {
	if (other.coefficients_.size() > this->coefficients_.size())
		this->coefficients_.resize(other.coefficients_.size(), 0);
	for (std::size_t i = 0; i < other.coefficients_.size(); i++)
		this->coefficients_[i] = gf256::add(
		    this->coefficients_[i], other.coefficients_[i]
		);
	trim();
	return *this;
}

gfpolynomial& gfpolynomial::operator*=(gf256::element scalar) {
	if (scalar == 0) {
		this->coefficients_.clear();
		return *this;
	}
	for (auto& coefficient : this->coefficients_)
		coefficient = gf256::mul(coefficient, scalar);
	return *this;
}

gfpolynomial& gfpolynomial::truncate(unsigned limit) {
	if (limit < this->coefficients_.size()) this->coefficients_.resize(limit);
	trim();
	return *this;
}

void gfpolynomial::trim() {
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

gfpolynomial operator*(const gfpolynomial& a, const gfpolynomial& b) {
	if (a.zero() || b.zero()) return {};
	int maxdeg = a.degree() + b.degree();
	std::vector<gf256::element> ret(static_cast<std::size_t>(maxdeg) + 1, 0U);
	for (int i = 0; i <= maxdeg; ++i) {
		gf256::element qb = 0U;
		int max_j = std::min(i, a.degree());
		int min_j = std::max(0, i - b.degree());
		for (int j = min_j; j <= max_j; ++j) {
			int k = i - j;
			qb = gf256::add(qb, gf256::mul(a.at(j), b.at(k)));
		}
		ret[static_cast<std::size_t>(i)] = qb;
	}
	return gfpolynomial(std::move(ret));
}

std::pair<gfpolynomial, gfpolynomial> divmod(const gfpolynomial& a, const gfpolynomial& b) {
	assert(!b.zero() && "division by zero");
	int i = a.degree() - b.degree();
	if (i < 0) return { gfpolynomial{}, a };

	std::vector<gf256::element> r;
	for (int deg = 0; deg <= a.degree(); deg++) r.push_back(a.at(deg));
	std::vector<gf256::element> q(static_cast<std::size_t>(i) + 1, 0U);
	gf256::element inv_b_max = gf256::inv(b.at(b.degree()));

	for (; i >= 0; --i) {
		gf256::element a_max = r.back();
		const auto u = static_cast<std::size_t>(i);
		q[u] = gf256::mul(a_max, inv_b_max);
		for (std::size_t j = 0; j < static_cast<std::size_t>(b.degree()); ++j)
			r[u + j] ^= gf256::mul(q[u], b.at(static_cast<int>(j)));
		r.erase(r.end() - 1);
	}
	return { gfpolynomial(std::move(q)), gfpolynomial(std::move(r)) };
}

gf256::element eval(const gfpolynomial& p, gf256::element x) {
	gf256::element ret = p.at(p.degree());
	for (int i = p.degree() - 1; i >= 0; --i) {
		ret = gf256::add(
		    p.at(i),
		    gf256::mul(ret, x)
		);
	}
	return ret;
}
