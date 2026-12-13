#pragma once
#include <cstdint>
#include <string>
#include <filesystem>

struct params {
	enum class status : std::uint8_t {
		ok = 0,
		error,
	} status = status::error;
	unsigned n;
	unsigned r;
	std::filesystem::path symbolfile;
	std::filesystem::path erasfile;
	std::string errordesc;
};

params read_params(int argc, char** argv);
