#pragma once
#include <array>

enum class decode_status : std::uint8_t {
	no_error,
	error_corrected,
	decode_failed
};

decode_status decode_block(
	unsigned n, unsigned r,
	const std::array<char, 255>& symbol,
	const std::array<char, 255>& eras,
	std::array<char, 255>& out
);