#pragma once
#include <array>

enum class DECODE_STATUS {
	NO_ERROR,
	ERROR_CORRECTED,
	DECODE_FAILED
};

DECODE_STATUS decode_block(
	unsigned n, unsigned r,
	const std::array<char, 255>& symbol,
	const std::array<char, 255>& eras,
	std::array<char, 255>& out
);