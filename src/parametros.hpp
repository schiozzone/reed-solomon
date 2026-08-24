#pragma once
#include <string>
#include <filesystem>

struct Params {
	enum class STATUS {
		OK = 0,
		ERROR
	} status = STATUS::ERROR;
	unsigned n;
	unsigned r;
	std::filesystem::path symbolfile;
	std::filesystem::path erasfile;
	std::string errordesc;
};

Params read_params(int argc, char** argv);