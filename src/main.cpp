#include "parametros.hpp"
#include "decoder.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <array>

int main(int argc, char** argv) {
	params p = read_params(argc, argv);
	if (p.status == params::status::error) {
		std::stringstream ss;
		ss << "Error:\n" << p.errordesc;
		ss << "Uso correcto:\trsdecode n r symbolfile erasfile\n";
		ss << "n          es el largo de código\n";
		ss << "r          es la redundancia\n";
		ss << "symbolfile es un archivo de símbolos posiblemente corruptos\n";
		ss << "erasfile   es un archivo de bytes que caracteriza los lugares de símbolos borrados\n";
		ss << "(0 < r < n < 256)\n";
		std::cerr << ss.str();
		return 1;
	}
	std::filesystem::path outpath(p.symbolfile);
	outpath.replace_extension(".out");

	std::fstream symbolfile(p.symbolfile, std::ios::in | std::ios::binary);
	std::fstream erasfile(p.erasfile, std::ios::in | std::ios::binary);
	std::fstream outfile(outpath, std::ios::out | std::ios::binary | std::ios::trunc);

	std::array<char, 255> symbol_block{};
	std::array<char, 255> eras_block{};
	std::array<char, 255> out_block{};

	long long block_noerror_count = 0;
	long long block_corrected_count = 0;
	long long block_failed_count = 0;
	
	bool exit = false;
	while (!exit) {
		// Leo un bloque
		symbolfile.read(symbol_block.data(), p.n);
		erasfile.read(eras_block.data(), p.n);
		long long symbol_readcount = symbolfile.gcount();
		long long eras_readcount = erasfile.gcount();
		// Condición de salida
		exit =
			symbol_readcount != p.n ||
			eras_readcount != p.n ||
			!symbolfile.good() ||
			!erasfile.good();
		if (exit) break; // Early break
		// Decodificar (de momento no hace nada)
		decode_status status = decode_block(p.n, p.r, symbol_block, eras_block, out_block);
		block_noerror_count += (status == decode_status::no_error ? 1 : 0);
		block_corrected_count += (status == decode_status::error_corrected ? 1 : 0);
		block_failed_count += (status == decode_status::decode_failed ? 1 : 0);
		// Escribo el bloque
		outfile.write(out_block.data(), p.n - p.r);
	}

	// Imprimir estadísticas
	std::cout << "Decodificación finalizada"
		<< "\nBloques sin errores : " << block_noerror_count
		<< "\nBloques corregidos : " << block_corrected_count
		<< "\nFallas de decodificación : " << block_failed_count
		<< std::endl;
	return 0;
}