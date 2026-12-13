#include "parametros.hpp"
#include <reed-solomon/decoder.hpp>
#include <iostream>
#include <fstream>
#include <sstream>
#include <array>

int main(int argc, char** argv) {
	params p = read_params(argc, argv);
	if (p.status == params::status::error) {
		std::stringstream ss;
		ss << "Error:\n"
		   << p.errordesc;
		ss << "Usage:\treed-solomon n r symbolfile erasfile\n";
		ss << "n          is the code length\n";
		ss << "r          is the redundancy\n";
		ss << "symbolfile is a file with possibly corrupted symbols\n";
		ss << "erasfile   is a file that contains the positions of the erasures\n";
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
		// Read block
		symbolfile.read(symbol_block.data(), p.n);
		erasfile.read(eras_block.data(), p.n);
		long long symbol_readcount = symbolfile.gcount();
		long long eras_readcount = erasfile.gcount();
		// Exit condition
		exit =
		    symbol_readcount != p.n ||
		    eras_readcount != p.n ||
		    !symbolfile.good() ||
		    !erasfile.good();
		if (exit) break; // Early break
		// Decode
		decode_status status = decode_block(p.n, p.r, symbol_block, eras_block, out_block);
		block_noerror_count += (status == decode_status::no_error ? 1 : 0);
		block_corrected_count += (status == decode_status::error_corrected ? 1 : 0);
		block_failed_count += (status == decode_status::decode_failed ? 1 : 0);
		// Write block
		outfile.write(out_block.data(), p.n - p.r);
	}

	// Print statistics
	std::cout << "Decoding finished"
	          << "\nBlocks with no errors : " << block_noerror_count
	          << "\nBlocks with corrections : " << block_corrected_count
	          << "\nDecoding failures : " << block_failed_count
	          << std::endl;
	return 0;
}
