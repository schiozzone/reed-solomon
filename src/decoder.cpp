#include "decoder.h"
#include "GF256/gf256.h"
#include <vector>
#include <algorithm>
#include <cstring>
#include <stdexcept> 

using gfpolynomial = std::vector<unsigned>;

/* FUNCIONES AUXILIARES PARA POLINOMIOS EN GF(256) */

// Grado del gfpolynomial
inline int gfpolydeg(const gfpolynomial& poly) {
	return poly.size() - 1;
}

// Elimina coeficientes innecesarios del gfpolynomial
void gfpolytrim(gfpolynomial& poly) {
	int remove = 0;
	int i = poly.size() - 1;
	while (i >= 0 && poly[i--] == 0) ++remove;
	if (remove) poly.erase(poly.end() - remove, poly.end());
}

// Devuelve a div b
gfpolynomial gfpolydiv(gfpolynomial a, const gfpolynomial& b) {
	int i = gfpolydeg(a) - gfpolydeg(b);
	gfpolynomial q(i + 1, 0u);
	unsigned inv_b_max = gfinv(b[gfpolydeg(b)]);
	for (; i >= 0; --i) {
		unsigned a_max = a[gfpolydeg(a)];
		q[i] = gfmul(a_max, inv_b_max);
		for (int j = 0; j < gfpolydeg(b); ++j)
			a[i + j] ^= gfmul(q[i], b[j]); // a = gfadd(a, gfmul(...))
		a.erase(a.end() - 1);
	}
	return q;
}

// Realiza a -= q * b
void gfpolysubmult(gfpolynomial& a, const gfpolynomial& q, const gfpolynomial& b) {
	int maxdeg = gfpolydeg(q) + gfpolydeg(b);
	if (maxdeg > gfpolydeg(a)) a.resize(maxdeg + 1, 0u);
	for (int i = 0; i <= maxdeg; ++i) {
		unsigned qb = 0u;
		int max_j = std::min(i, gfpolydeg(q));
		int min_j = std::max(0, i - gfpolydeg(b));
		for (int j = min_j; j <= max_j; ++j) {
			int k = i - j;
			qb = gfadd(qb, gfmul(q[j], b[k]));
		}
		a[i] = gfadd(a[i], qb);
	}
	gfpolytrim(a);
}

/* FUNCIONES AUXILIARES PARA `decode_block` */

gfpolynomial compute_syndrome(const std::array<char, 255>& symbol, int n, int r) {
	gfpolynomial ret;
	for (int l = 0; l < r; ++l) {
		unsigned s_l = 0;
		for (int j = 1; j <= n; ++j) {
			unsigned y_j = (unsigned char)symbol[n - j];
			unsigned a = gfalog((j - 1) * (1 + l));
			s_l = gfadd(s_l, gfmul(y_j, a));
		}
		ret.push_back(s_l);
	}
	return ret;
}

void add_erasures_to_syndrome(gfpolynomial& syndrome, const std::array<char, 255>& eras, int n) {
	gfpolynomial m(1, 1u);
	for (int i = 0; i < n; ++i) {
		if (eras[n - i - 1] == 0) continue;
		// m *= (1 - a_j*x), o sea,
		// m -= a_j*x*m
		unsigned a_j = gfalog(i);
		m.push_back(0u);
		for (int i = gfpolydeg(m) - 1; i >= 0; --i) {
			m[i + 1] ^= gfmul(m[i], a_j);
		}
	}
	// ~S(x) = S(x)M(x) (mod x^r)
	for (int i = gfpolydeg(syndrome); i >= 0; --i) {
		// syndrome[i] *= m[0] (m[0] es 1)
		int min_j = std::max(0, i - gfpolydeg(m));
		for (int j = i - 1; j >= min_j; --j)
			syndrome[i] ^= gfmul(syndrome[j], m[i - j]);
	}
}

std::pair <
	gfpolynomial, // Lamda
	gfpolynomial  // Gamma
> euclid(int r, const gfpolynomial& syndrome, int rho) {
	gfpolynomial r_prev(r, 0u), r_now(syndrome);
	r_prev.push_back(gfalog(0)); // r_prev = x^r
	gfpolynomial t_prev{}, t_now(1, 1u);
	while (r + rho <= 2 * gfpolydeg(r_now)) {
		// q = r_prev div r_now
		gfpolynomial q = gfpolydiv(r_prev, r_now);
		// r_new = r_prev - q * r_now
		gfpolysubmult(r_prev, q, r_now);
		r_prev.swap(r_now);
		// t_new = t_prev - q * t_now
		gfpolysubmult(t_prev, q, t_now);
		t_prev.swap(t_now);
	}
	// c = t_h(0)^-1
	unsigned c = gfinv(t_now[0]);
	// lambda = c * t_h
	for (int i = gfpolydeg(t_now); i > 0; --i) t_now[i] = gfmul(t_now[i], c);
	t_now[0] = 1;
	// gamma = c * r_h
	for (int i = gfpolydeg(r_now); i >= 0; --i) r_now[i] = gfmul(r_now[i], c);
	return std::make_pair(t_now, r_now);
}

std::vector<unsigned> chien(int n, gfpolynomial lambda) {
	std::vector<unsigned> errors(n, 0u);
	for (int k = 1; k <= n; ++k) {
		unsigned inv_a_k = gfinv(gfalog(k - 1));
		unsigned eval = lambda[gfpolydeg(lambda)];
		for (int i = gfpolydeg(lambda) - 1; i >= 0; --i) {
			eval = gfmul(eval, inv_a_k);
			eval ^= lambda[i];
		}
		// Lambda(a_k) = 0 => Hay error en k
		if (eval == 0) errors[k - 1] = 1;
	}
	return errors;
}

std::vector<unsigned> forney(const std::vector<unsigned>& positions, gfpolynomial gamma) {
	std::vector<unsigned> errors(positions);
	for (int k = 0; k < positions.size(); ++k) {
		if (positions[k] == 0) continue;
		unsigned inv_lambda_prima = gfalog(k);
		//unsigned inv_lambda_prima = k;
		unsigned inv_a_k = gfinv(gfalog(k));
		for (int m = 0; m < positions.size(); ++m) {
			if (k == m || positions[m] == 0) continue;
			inv_lambda_prima = gfmul(inv_lambda_prima, gfadd(1u, gfmul(gfalog(m), inv_a_k)));
			//inv_lambda_prima += gflog(1u ^ gfmul(gfalog(m), inv_a_k));
		}
		inv_lambda_prima = gfinv(inv_lambda_prima);
		//inv_lambda_prima = _gfalog[_GLOB_QM1 - (inv_lambda_prima % _GLOB_QM1)];
		unsigned eval = gamma[gfpolydeg(gamma)];
		for (int i = gfpolydeg(gamma) - 1; i >= 0; --i) {
			eval = gfmul(eval, inv_a_k);
			eval ^= gamma[i];
		}
		errors[k] = gfmul(eval, inv_lambda_prima);
	}
	return errors;
}


DECODE_STATUS decode_block(
	int n, int r,
	const std::array<char, 255>& symbol,
	const std::array<char, 255>& eras,
	std::array<char, 255>& out
) {
	// Copio la entrada a la salida
	memcpy(out.data(), symbol.data(), 255);

	// Calculo el síndrome (syndrome[l] = s_l)
	gfpolynomial syndrome = compute_syndrome(symbol, n, r);
	// Contar borraduras
	int rho = 0;
	for (int i = 0; i < n; ++i)
		if (eras[i]) ++rho;
	// Modificar síndrome en caso de borraduras
	if (rho > r)
		return DECODE_STATUS::DECODE_FAILED;
	if (rho) add_erasures_to_syndrome(syndrome, eras, n);
	// Si S(x) = 0 entonces no hay errores
	bool no_error = true;
	for (unsigned s_l : syndrome) no_error &= s_l == 0;
	if (no_error) return DECODE_STATUS::NO_ERROR;

	// Uso algoritmo de Euclides
	gfpolytrim(syndrome);
	auto [lambda, gamma] = euclid(r, syndrome, rho);
	if (gfpolydeg(gamma) >= rho + gfpolydeg(lambda)
		|| 2 * gfpolydeg(lambda) > r - rho)
		return DECODE_STATUS::DECODE_FAILED;

	// Encuentro y calculo los errores usando busqueda de Chien y el alrgoritmo de Forney
	std::vector<unsigned> error_positions = chien(n, lambda);
	int count_roots = gfpolydeg(lambda);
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
		out[n - j] = gfadd((unsigned char)out[n - j], errors[j - 1]);
	return DECODE_STATUS::ERROR_CORRECTED;
}
