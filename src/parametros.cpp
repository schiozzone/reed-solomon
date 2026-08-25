#include "parametros.hpp"
#include <sstream>

params read_params(int argc, char** argv) {
	params ret;
	if (argc < 5) {
		ret.errordesc = "Número incorrecto de argumentos\n";
		return ret;
	}
	try {
		ret.n = std::stoi(argv[1]);
		ret.r = std::stoi(argv[2]);
	}
	catch (const std::exception& e) {
		ret.errordesc = "Error al convertir 'n' y 'r' a enteros\n";
		return ret;
	}
	if (ret.r >= ret.n || ret.n >= 256 || ret.r <= 0) {
		ret.errordesc = "'n' y 'r' no son valores válidos\n";
		return ret;
	}
	try {
		ret.symbolfile = std::filesystem::path(argv[3]);
		ret.erasfile = std::filesystem::path(argv[4]);
	}
	catch (const std::exception& e) {
		ret.errordesc = "No se pudo leer el nombre de los archivos de entrada\n";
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
		ss << "El archivo de símbolos " << ret.symbolfile << " no existe o no es un archivo\n";
		ret.errordesc = ss.str();
		return ret;
	}
	error |= !std::filesystem::exists(ret.erasfile, exists_error);
	error |= !std::filesystem::is_regular_file(ret.erasfile, isfile_error);
	eras_size = std::filesystem::file_size(ret.erasfile, size_error);
	if (error || exists_error || isfile_error || size_error) {
		std::stringstream ss;
		ss << "El archivo de borraduras " << ret.erasfile << " no existe o no es un archivo\n";
		ret.errordesc = ss.str();
		return ret;
	}
	if (symbol_size != eras_size) {
		std::stringstream ss;
		ss << "Los archivos no tienen el mismo tamaño (" << symbol_size << " vs " << eras_size << ")\n";
		ret.errordesc = ss.str();
		return ret;
	}
	ret.status = params::status::ok;
	return ret;
}
