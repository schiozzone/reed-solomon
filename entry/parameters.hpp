#pragma once
#include <cstdint>
#include <span>
#include <string>
#include <filesystem>

struct Params {
	enum class Status : std::uint8_t {
		ok = 0,
		error,
	} status = Status::error;
	unsigned n = 0;
	unsigned r = 0;
	std::filesystem::path symbolfile;
	std::filesystem::path erasfile;
	std::string errordesc;
};

Params readParams(std::span<char* const> args);
