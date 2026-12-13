#include <catch2/catch_test_macros.hpp>
#include <reed-solomon/decoder.hpp>

#include <array>
#include <cstddef>
#include <initializer_list>
#include <utility>

namespace {

	constexpr unsigned n = 255;
	constexpr unsigned r = 32;
	constexpr std::array<char, 255> zero_codeword{}; // Codeword of every linear code
	constexpr std::array<char, 255> no_erasures{};

	std::array<char, 255> zeroBlockWith(std::initializer_list<std::pair<std::size_t, char>> position_symbol_pairs) {
		std::array<char, 255> ret{};
		for (const auto& [position, symbol] : position_symbol_pairs) ret[position] = symbol;
		return ret;
	}

}

TEST_CASE("decodeBlock reports the zero codeword as clean") {
	// Arrange
	std::array<char, 255> out{};

	// Act
	const DecodeStatus status = decodeBlock(n, r, zero_codeword, no_erasures, out);

	// Assert
	CHECK(status == DecodeStatus::no_error);
}

TEST_CASE("decodeBlock corrects one error in the zero codeword") {
	// Arrange
	const std::array<char, 255> symbol = zeroBlockWith({ { 100, 42 } });
	std::array<char, 255> out{};

	// Act
	const DecodeStatus status = decodeBlock(n, r, symbol, no_erasures, out);

	// Assert
	CHECK(status == DecodeStatus::error_corrected);
	CHECK(out == zero_codeword);
}

TEST_CASE("decodeBlock corrects an error and an erasure in the zero codeword") {
	// Arrange
	const std::array<char, 255> symbol = zeroBlockWith({ { 100, 42 }, { 7, 3 } });
	const std::array<char, 255> eras = zeroBlockWith({ { 7, 1 } });
	std::array<char, 255> out{};

	// Act
	const DecodeStatus status = decodeBlock(n, r, symbol, eras, out);

	// Assert
	CHECK(status == DecodeStatus::error_corrected);
	CHECK(out == zero_codeword);
}
