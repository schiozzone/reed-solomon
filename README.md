# reed-solomon

CLI decoder for shortened Reed-Solomon codes over GF(256) written in C++23 with a focus on correctness.

## Usage

`reed-solomon-cli n r symbolfile erasfile` where `n` is the code's length, `r` is the redundancy, and `symbolfile`/`erasfile` are the input files.

## Build

On Windows, you may install the required dependencies using `scoop import scoopfile.json`.

Run `xmake f -m [debug|release] --entry=y` to configure the project, then `xmake -r` to compile.

## Tests

Run `xmake f --tests=y` to enable the tests, then `xmake test` to run them. They check the decoder against the reference vectors in `tests/data`.

Add `--sanitizer=address,undefined` to run them under ASan and UBSan (on Windows this also needs `--llvm=y`), or use `xmake memcheck` on Linux to run them under Valgrind.

## Docs

My original Spanish notes were OCR'd and can be read in [docs/theory.md](docs/theory.md). Translated snippets of that text have been added to the code where relevant.