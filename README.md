# reed-solomon

CLI decoder for shortened Reed-Solomon codes over GF(256) written in C++23 with a focus on correctness.

## Usage

`reed-solomon n r symbolfile erasfile` where `n` is the code's length, `r` is the redundancy, and `symbolfile`/`erasfile` are the input files.

## Docs

My original Spanish notes were OCR'd and can be read in [docs/theory.md](docs/theory.md). Translated snippets of that text have been added to the code where relevant.