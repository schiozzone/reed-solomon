#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators_range.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>
#include <reed-solomon/decoder.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <span>
#include <vector>

using Catch::Matchers::RangeEquals;

// (40, 30) code, 100 blocks, from an independent encoder and channel

namespace {

	constexpr unsigned n = 40;
	constexpr unsigned r = 10;
	constexpr unsigned k = n - r;
	constexpr std::size_t blocks = 100;

	// Blocks that arrive damaged
	constexpr std::array<std::size_t, 12> corrected_blocks{ 17, 26, 27, 35, 45, 46, 49, 51, 58, 67, 91, 92 };

	std::vector<char> readFile(const char* name, std::size_t size) {
		std::ifstream in(std::filesystem::path("tests/data") / name, std::ios::binary);
		REQUIRE(in);
		std::vector<char> ret{ std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>() };
		REQUIRE(ret.size() == size);
		return ret;
	}

	std::array<char, 255> block(const std::vector<char>& file, std::size_t index) {
		std::array<char, 255> ret{};
		std::copy_n(file.data() + index * n, n, ret.begin());
		return ret;
	}

	std::span<const char> expectedMessage(const std::vector<char>& file, std::size_t index) { return { file.data() + index * k, k }; }

	std::span<const char> decodedMessage(const std::array<char, 255>& out) { return { out.data(), k }; }

}

TEST_CASE("the reference encoding of hello.dat decodes clean") {
	// Arrange
	const std::vector<char> expected = readFile("hello.dat", k);
	const std::vector<char> codeword = readFile("hello.rse", n);
	const std::array<char, 255> no_erasures{};
	std::array<char, 255> out{};

	// Act
	const DecodeStatus status = decodeBlock(n, r, block(codeword, 0), no_erasures, out);

	// Assert
	CHECK(status == DecodeStatus::no_error);
	CHECK_THAT(decodedMessage(out), RangeEquals(expected));
}

TEST_CASE("every reference codeword decodes clean") {
	const std::size_t b = GENERATE(Catch::Generators::range(std::size_t{ 0 }, blocks));
	CAPTURE(b);

	// Arrange
	const std::vector<char> messages = readFile("reference.dat", blocks * k);
	const std::vector<char> codewords = readFile("reference.rse", blocks * n);
	const std::array<char, 255> no_erasures{};
	std::array<char, 255> out{};

	// Act
	const DecodeStatus status = decodeBlock(n, r, block(codewords, b), no_erasures, out);

	// Assert
	CHECK(status == DecodeStatus::no_error);
	CHECK_THAT(decodedMessage(out), RangeEquals(expectedMessage(messages, b)));
}

TEST_CASE("the reference transmission decodes to the original messages") {
	const std::size_t b = GENERATE(Catch::Generators::range(std::size_t{ 0 }, blocks));
	CAPTURE(b);

	// Arrange
	const std::vector<char> messages = readFile("reference.dat", blocks * k);
	const std::vector<char> received = readFile("reference.ech", blocks * n);
	const std::vector<char> erasures = readFile("reference.eras", blocks * n);
	const DecodeStatus expected = std::ranges::contains(corrected_blocks, b) ? DecodeStatus::error_corrected : DecodeStatus::no_error;
	std::array<char, 255> out{};

	// Act
	const DecodeStatus status = decodeBlock(n, r, block(received, b), block(erasures, b), out);

	// Assert
	CHECK(status == expected);
	CHECK_THAT(decodedMessage(out), RangeEquals(expectedMessage(messages, b)));
}
