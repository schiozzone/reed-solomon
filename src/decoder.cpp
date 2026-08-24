#include "decoder.hpp"
#include <vector>
#include <algorithm>
#include <cstring>
#include <stdexcept>

#include "poly.hpp"

gfpolynomial compute_syndrome(const std::array<char, 255>& symbol, unsigned n, unsigned r) {
	std::vector<gf256::element> ret;
	for (int l = 0; l < r; ++l) {
		unsigned s_l = 0;
		for (int j = 1; j <= n; ++j) {
			unsigned y_j = (unsigned char)symbol[n - j];
			unsigned a = gf256::exp((j - 1) * (1 + l));
			s_l = gf256::add(s_l, gf256::mul(y_j, a));
		}
		ret.push_back(s_l);
	}
	return gfpolynomial(std::move(ret));
}

void add_erasures_to_syndrome(gfpolynomial& syndrome, const std::array<char, 255>& eras, unsigned n, unsigned r) {
	gfpolynomial m = gfpolynomial::locator(n, [&](int i) -> gf256::element {
		return eras[n - i - 1] ? gf256::exp(i) : 0;
	});
	// ~S(x) = S(x)M(x) (mod x^r)
	syndrome = (syndrome * m).truncate(r);
}

std::pair <
	gfpolynomial, // Lamda
	gfpolynomial  // Gamma
> euclid(int r, const gfpolynomial& syndrome, int rho) {
	gfpolynomial r_prev = gfpolynomial::monomial(r);
	gfpolynomial r_now(syndrome);
	gfpolynomial t_prev{};
	gfpolynomial t_now{1};
	while (r + rho <= 2 * r_now.degree()) {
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
	unsigned c = gf256::inv(t_now.at(0));
	// lambda = c * t_h
	t_now *= c;
	// gamma = c * r_h
	r_now *= c;
	return std::make_pair(t_now, r_now);
}

std::vector<unsigned> chien(int n, gfpolynomial lambda) {
	std::vector<unsigned> errors(n, 0u);
	for (int k = 1; k <= n; ++k) {
		unsigned inv_a_k = gf256::inv(gf256::exp(k - 1));
		unsigned val = eval(lambda, inv_a_k);
		// Lambda(a_k) = 0 => Hay error en k
		if (val == 0) errors[k - 1] = 1;
	}
	return errors;
}

std::vector<unsigned> forney(const std::vector<unsigned>& positions, gfpolynomial gamma) {
	std::vector<unsigned> errors(positions);
	for (int k = 0; k < positions.size(); ++k) {
		if (positions[k] == 0) continue;
		unsigned inv_lambda_prima = gf256::exp(k);
		//unsigned inv_lambda_prima = k;
		unsigned inv_a_k = gf256::inv(gf256::exp(k));
		for (int m = 0; m < positions.size(); ++m) {
			if (k == m || positions[m] == 0) continue;
			inv_lambda_prima = gf256::mul(inv_lambda_prima, gf256::add(1u, gf256::mul(gf256::exp(m), inv_a_k)));
			//inv_lambda_prima += gf256::log(1u ^ gf256::mul(gf256::exp(m), inv_a_k));
		}
		inv_lambda_prima = gf256::inv(inv_lambda_prima);
		//inv_lambda_prima = _gfalog[_GLOB_QM1 - (inv_lambda_prima % _GLOB_QM1)];
		unsigned val = eval(gamma, inv_a_k);
		errors[k] = gf256::mul(val, inv_lambda_prima);
	}
	return errors;
}


DECODE_STATUS decode_block(
	unsigned n, unsigned r,
	const std::array<char, 255>& symbol,
	const std::array<char, 255>& eras,
	std::array<char, 255>& out
) {
	// Copio la entrada a la salida
	memcpy(out.data(), symbol.data(), 255);

	// Calculo el síndrome (syndrome[l] = s_l)
	gfpolynomial syndrome = compute_syndrome(symbol, n, r);
	// Contar borraduras
	unsigned rho = 0;
	for (int i = 0; i < n; ++i)
		if (eras[i]) ++rho;
	// Modificar síndrome en caso de borraduras
	if (rho > r)
		return DECODE_STATUS::DECODE_FAILED;
	if (rho) add_erasures_to_syndrome(syndrome, eras, n, r);
	// Si S(x) = 0 entonces no hay errores
	if (syndrome.zero()) return DECODE_STATUS::NO_ERROR;

	// Uso algoritmo de Euclides
	auto [lambda, gamma] = euclid(r, syndrome, rho);
	assert(!lambda.zero() && "euclid() is broken!");
	if (gamma.degree() >= rho + lambda.degree()
		|| 2 * lambda.degree() > r - rho)
		return DECODE_STATUS::DECODE_FAILED;

	// Encuentro y calculo los errores usando busqueda de Chien y el alrgoritmo de Forney
	std::vector<unsigned> error_positions = chien(n, lambda);
	int count_roots = lambda.degree();
	for (unsigned e : error_positions) count_roots -= e;
	if (count_roots)
		return DECODE_STATUS::DECODE_FAILED; // Número de raices distinto al grado de lambda

	if (rho) // Agrego borraduras si las hay
		for (int i = 1; i <= n; ++i) { if (eras[n - i]) error_positions[i - 1] = 1u; }
	std::vector<unsigned> errors = forney(error_positions, gamma);
	int wt = 0;
	for (int i = 0; i < n; ++i)
		if (error_positions[i] && !eras[n - i - 1]) {
			if (!errors[i])
				return DECODE_STATUS::DECODE_FAILED;
			else ++wt;
		}
	if (2 * wt > r - rho)
		return DECODE_STATUS::DECODE_FAILED;

	// Aplico errores
	for (int j = 1; j <= n; ++j)
		out[n - j] = gf256::add((unsigned char)out[n - j], errors[j - 1]);
	return DECODE_STATUS::ERROR_CORRECTED;
}
