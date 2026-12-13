#pragma once
#include <array>
#include <cstdint>

/*
    Shortened Reed-Solomon code over GF(256) with length n <= 255, redundancy r and dimension k = n - r. Its minimum distance is d = r + 1, which meets the Singleton bound, so the code is MDS (Maximum Distance Separable).
    Coordinate j (1 <= j <= n) has locator \alpha_j = \alpha^(j-1), and the codeword polynomial is c(x) = sum_j c_j x^(j-1). Blocks are stored most significant first: block[n - j] holds c_j.
    The encoding leaves the k message symbols first in the block and the r check symbols last, c(x) = x^r u(x) - (x^r u(x) mod g(x)).
    With tau errors and rho erasures it decodes when 2 tau + rho <= r.
*/

enum class decode_status : std::uint8_t {
	no_error,
	error_corrected,
	decode_failed,
};

decode_status decode_block(
    unsigned n, unsigned r,
    const std::array<char, 255>& symbol,
    const std::array<char, 255>& eras,
    std::array<char, 255>& out
);
