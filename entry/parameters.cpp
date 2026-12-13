#include "parameters.hpp"
#include <sstream>

Params readParams(std::span<char* const> args) {
	Params ret;
	if (args.size() < 5) {
		ret.errordesc = "Incorrect number of arguments\n";
		return ret;
	}
	try {
		ret.n = static_cast<unsigned>(std::stoi(args[1]));
		ret.r = static_cast<unsigned>(std::stoi(args[2]));
	}
	catch (const std::exception&) {
		ret.errordesc = "Error converting 'n' and 'r' to integers\n";
		return ret;
	}
	if (ret.r >= ret.n || ret.n >= 256 || ret.r <= 0) {
		ret.errordesc = "'n' and 'r' are not valid\n";
		return ret;
	}
	try {
		ret.symbolfile = std::filesystem::path(args[3]);
		ret.erasfile = std::filesystem::path(args[4]);
	}
	catch (const std::exception&) {
		ret.errordesc = "Input files' names could not be read\n";
		return ret;
	}
	std::error_code exists_error;
	std::error_code isfile_error;
	std::error_code size_error;
	bool error = false;
	std::uintmax_t symbol_size = 0;
	std::uintmax_t eras_size = 0;
	error |= !std::filesystem::exists(ret.symbolfile, exists_error);
	error |= !std::filesystem::is_regular_file(ret.symbolfile, isfile_error);
	symbol_size = std::filesystem::file_size(ret.symbolfile, size_error);
	if (error || exists_error || isfile_error || size_error) {
		std::stringstream ss;
		ss << "The symbol file " << ret.symbolfile << " does not exist or is not a file\n";
		ret.errordesc = ss.str();
		return ret;
	}
	error |= !std::filesystem::exists(ret.erasfile, exists_error);
	error |= !std::filesystem::is_regular_file(ret.erasfile, isfile_error);
	eras_size = std::filesystem::file_size(ret.erasfile, size_error);
	if (error || exists_error || isfile_error || size_error) {
		std::stringstream ss;
		ss << "The erasures file " << ret.erasfile << " does not exist or is not a file\n";
		ret.errordesc = ss.str();
		return ret;
	}
	if (symbol_size != eras_size) {
		std::stringstream ss;
		ss << "The files don't have the same size (" << symbol_size << " vs " << eras_size << ")\n";
		ret.errordesc = ss.str();
		return ret;
	}
	ret.status = Params::Status::ok;
	return ret;
}
