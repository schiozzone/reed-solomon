#include <reed-solomon/decoder.hpp>
#include <vector>
#include <algorithm>
#include <cstring>

#include "poly.hpp"
/*
    S_l = y(\alpha^(l+1)) for 0 <= l < r. Every codeword vanishes there, so for y = c + e only the error remains:
    S(x) = sum_l S_l x^l == sum_j e_j \alpha_j / (1 - \alpha_j x) (mod x^r)
*/
gf256::Polynomial computeSyndrome(const std::array<char, 255>& symbol, unsigned n, unsigned r) {
	std::vector<gf256::Element> ret;
	for (unsigned l = 0; l < r; ++l) {
		gf256::Element s_l = 0;
		for (unsigned j = 1; j <= n; ++j) {
			const auto y_j = static_cast<gf256::Element>(symbol[n - j]);
			const auto a = gf256::exp(static_cast<int>((j - 1) * (1 + l)));
			s_l = gf256::add(s_l, gf256::mul(y_j, a));
		}
		ret.push_back(s_l);
	}
	return gf256::Polynomial(std::move(ret));
}
/*
    M(x) = prod_{j in K} (1 - \alpha_j x) locates the known erasures K. Folding it into the syndrome keeps the key equation in the same shape, and \Lambda is left to locate only the unknown errors J.
*/
void addErasuresToSyndrome(gf256::Polynomial& syndrome, const std::array<char, 255>& eras, unsigned n, unsigned r) {
	const gf256::Polynomial m = gf256::Polynomial::locator(n, [&](unsigned i) -> gf256::Element {
		return eras[n - i - 1] ? gf256::exp(static_cast<int>(i)) : 0;
	});
	// ~S(x) = S(x)M(x) (mod x^r)
	syndrome = (syndrome * m).truncate(r);
}

/*
    Solves the key equation \Lambda(x) ~S(x) == \Gamma(x) (mod x^r), where
        \Lambda(x) = prod_{j in J} (1 - \alpha_j x)
        \Gamma(x)  = sum_{j in J u K} e_j \alpha_j prod_{m in J u K, m != j} (1 - \alpha_m x)
    Every step keeps t_i ~S == r_i (mod x^r). At the first h with deg r_h < (r + rho)/2 <= deg r_{h-1}, \Lambda = c t_h and \Gamma = c r_h, and \Lambda(0) = 1 fixes c.
*/
std::pair<
    gf256::Polynomial, // Lambda
    gf256::Polynomial  // Gamma
    >
euclid(unsigned r, const gf256::Polynomial& syndrome, unsigned rho) {
	gf256::Polynomial r_prev = gf256::Polynomial::monomial(r);
	gf256::Polynomial r_now(syndrome);
	gf256::Polynomial t_prev{};
	gf256::Polynomial t_now{ 1 };
	while (!r_now.zero() && r + rho <= 2 * static_cast<unsigned>(r_now.degree())) {
		// q = r_prev div r_now
		// r_new = r_prev - q * r_now
		auto [q, r_new] = divmod(r_prev, r_now);
		r_prev = std::move(r_new);
		std::swap(r_prev, r_now);
		// t_new = t_prev - q * t_now
		t_prev += q * t_now;
		std::swap(t_prev, t_now);
	}
	// c = t_h(0)^-1
	const auto c = gf256::inv(t_now.at(0));
	// lambda = c * t_h
	t_now *= c;
	// gamma = c * r_h
	r_now *= c;
	return std::make_pair(t_now, r_now);
}

std::vector<bool> chien(unsigned n, const gf256::Polynomial& lambda) {
	std::vector<bool> errors(n, false);
	for (unsigned k = 1; k <= n; ++k) {
		const auto inv_a_k = gf256::inv(gf256::exp(static_cast<int>(k - 1)));
		const auto val = eval(lambda, inv_a_k);
		// \Lambda(\alpha_k^-1) = 0 <=> k in J
		if (val == 0) errors[k - 1] = true;
	}
	return errors;
}

/*
    Forney for errors and erasures at once, over the positions in J u K:
        e_k = \Gamma(\alpha_k^-1) / (\alpha_k prod_{m != k} (1 - \alpha_m \alpha_k^-1))
    In \Gamma(\alpha_k^-1) only the j = k term survives. The denominator is (\Lambda M)'(\alpha_k^-1) up to sign, computed without building \Lambda M.
*/
std::vector<gf256::Element> forney(const std::vector<bool>& positions, const gf256::Polynomial& gamma) {
	std::vector<gf256::Element> errors(positions.size(), 0U);
	for (std::size_t k = 0; k < positions.size(); ++k) {
		if (!positions[k]) continue;
		auto inv_lambda_prima = gf256::exp(static_cast<int>(k));
		// unsigned inv_lambda_prima = k;
		const auto inv_a_k = gf256::inv(gf256::exp(static_cast<int>(k)));
		for (std::size_t m = 0; m < positions.size(); ++m) {
			if (k == m || !positions[m]) continue;
			inv_lambda_prima = gf256::mul(inv_lambda_prima, gf256::add(1U, gf256::mul(gf256::exp(static_cast<int>(m)), inv_a_k)));
			// inv_lambda_prima += gf256::log(1u ^ gf256::mul(gf256::exp(m), inv_a_k));
		}
		inv_lambda_prima = gf256::inv(inv_lambda_prima);
		// inv_lambda_prima = _gfalog[_GLOB_QM1 - (inv_lambda_prima % _GLOB_QM1)];
		const auto val = eval(gamma, inv_a_k);
		errors[k] = gf256::mul(val, inv_lambda_prima);
	}
	return errors;
}

DecodeStatus decodeBlock(
    unsigned n, unsigned r,
    const std::array<char, 255>& symbol,
    const std::array<char, 255>& eras,
    std::array<char, 255>& out
) {
	memcpy(out.data(), symbol.data(), 255);

	// syndrome[l] = s_l
	gf256::Polynomial syndrome = computeSyndrome(symbol, n, r);

	// Count erasures
	unsigned rho = 0;
	for (unsigned i = 0; i < n; ++i)
		if (eras[i] != 0) ++rho;

	// S(x) -> ~S(x)
	if (rho > r)
		return DecodeStatus::decode_failed;
	if (rho != 0) addErasuresToSyndrome(syndrome, eras, n, r);

	// If S(x) = 0 -> No errors
	if (syndrome.zero()) return DecodeStatus::no_error;

	// Euclid's algorithm
	auto [lambda, gamma] = euclid(r, syndrome, rho);
	assert(!lambda.zero() && "euclid() is broken!");
	const auto deg_lambda = static_cast<unsigned>(lambda.degree());
	const auto euclid_reminder_hit_zero = gamma.zero();
	// Both bounds hold for every pattern with 2 tau + rho <= r, so breaking one means too many errors
	if (euclid_reminder_hit_zero || static_cast<unsigned>(gamma.degree()) >= rho + deg_lambda || 2 * deg_lambda > r - rho)
		return DecodeStatus::decode_failed;

	// Find error and correct using Chien's search then Forney's algorithm
	auto error_positions = chien(n, lambda);
	if (std::ranges::count(error_positions, true) != lambda.degree())
		return DecodeStatus::decode_failed; // Number of roots != degree of Lambda

	if (rho != 0U) // Add erasures, if any
		for (unsigned i = 1; i <= n; ++i) {
			if (eras[n - i] != 0) error_positions[i - 1] = true;
		}
	auto errors = forney(error_positions, gamma);
	unsigned wt = 0;
	for (unsigned i = 0; i < n; ++i)
		if (error_positions[i] && eras[n - i - 1] == 0) {
			if (errors[i] == 0)
				return DecodeStatus::decode_failed;
			++wt;
		}
	if (2 * wt > r - rho)
		return DecodeStatus::decode_failed;

	// Apply errors
	for (unsigned j = 1; j <= n; ++j)
		out[n - j] = static_cast<char>(gf256::add(static_cast<gf256::Element>(out[n - j]), errors[j - 1]));
	return DecodeStatus::error_corrected;
}
