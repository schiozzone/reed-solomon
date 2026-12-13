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

	std::array<char, 255> zero_block_with(std::initializer_list<std::pair<std::size_t, char>> position_symbol_pairs) {
		std::array<char, 255> ret{};
		for (const auto& [position, symbol] : position_symbol_pairs) ret[position] = symbol;
		return ret;
	}

}

TEST_CASE("decode_block reports the zero codeword as clean") {
	// Arrange
	std::array<char, 255> out{};

	// Act
	const decode_status status = decode_block(n, r, zero_codeword, no_erasures, out);

	// Assert
	CHECK(status == decode_status::no_error);
}

TEST_CASE("decode_block corrects one error in the zero codeword") {
	// Arrange
	const std::array<char, 255> symbol = zero_block_with({ { 100, 42 } });
	std::array<char, 255> out{};

	// Act
	const decode_status status = decode_block(n, r, symbol, no_erasures, out);

	// Assert
	CHECK(status == decode_status::error_corrected);
	CHECK(out == zero_codeword);
}

TEST_CASE("decode_block corrects an error and an erasure in the zero codeword") {
	// Arrange
	const std::array<char, 255> symbol = zero_block_with({ { 100, 42 }, { 7, 3 } });
	const std::array<char, 255> eras = zero_block_with({ { 7, 1 } });
	std::array<char, 255> out{};

	// Act
	const decode_status status = decode_block(n, r, symbol, eras, out);

	// Assert
	CHECK(status == decode_status::error_corrected);
	CHECK(out == zero_codeword);
}
