# VantaSift

  [![CI](https://github.com/vantacorehq/vanta-sift/actions/workflows/ci.yml/badge.svg)](https://github.com/vantacorehq/vanta-sift/actions/workflows/ci.yml)
  ![C / x86-64 Assembly](https://img.shields.io/badge/C%20%2B%20x86--64-Assembly-00599C)
  ![License: AGPL-3.0-only](https://img.shields.io/badge/License-AGPL--3.0--only-blue)
<p align="center">
  <img src="docs/architecture.svg" alt="SIMD byte-search engine" width="100%">
</p>
Literal byte search for Linux x86-64, with a GNU Assembly matching engine and a streaming command-line interface.

VantaSift processes input one line at a time. Multi-byte patterns use Boyer–Moore–Horspool; single-byte, case-sensitive searches use an SSE2 scan. The C layer handles argument parsing, streaming, and output; the assembly engine performs the actual pattern search.

## Features

- Streaming input; memory use is proportional to the longest input line, not the total file size.
- Byte-oriented matching supports embedded NUL and high-bit bytes in haystacks.
- SSE2 path for single-byte, case-sensitive patterns.
- Boyer–Moore–Horspool for multi-byte patterns, using a 256-byte skip table.
- ASCII case-insensitive matching, line numbers, inverted selection, counts, file listing, and quiet mode.
- Public C API and static library.
- Deterministic differential tests, CLI integration tests, and sanitizer CI.

## Build

Requirements: Linux x86-64, GCC or Clang, GNU binutils, and GNU Make.

```sh
git clone https://github.com/vantacorehq/vanta-sift.git
cd vanta-sift
make
make test
```

Outputs:

- `build/vanta-sift` — command-line executable.
- `build/libvantasift.a` — static library.

## Usage

```sh
build/vanta-sift 'connection refused' server.log
build/vanta-sift -in 'timeout' app.log
build/vanta-sift -ic 'ERROR' *.log
build/vanta-sift -v 'healthcheck' service.log
journalctl -b | build/vanta-sift -in 'failed' -
build/vanta-sift -l 'panic' /var/log/*.log
build/vanta-sift -q 'ready' service.log
```

| Option | Meaning |
|---|---|
| `-i`, `--ignore-case` | ASCII case-insensitive matching |
| `-n`, `--line-number` | Prefix selected lines with one-based line numbers |
| `-v`, `--invert-match` | Select lines that do not match |
| `-c`, `--count` | Print selected-line counts |
| `-l`, `--files-with-matches` | Print each matching file once |
| `-q`, `--quiet` | Suppress output; communicate through exit status |
| `-h`, `--help` | Show help |
| `--version` | Show version |

Options can be combined (for example, `-in`). Use `--` before a pattern beginning with `-`. With no file argument, VantaSift reads standard input; a file argument of `-` also means standard input.

## Exit status

- `0`: at least one selected line was found.
- `1`: no selected lines were found.
- `2`: invalid option or input/output error.

## Assembly API

```c
#include "vanta_sift.h"

const unsigned char *vanta_find(
    const unsigned char *haystack,
    size_t haystack_len,
    const unsigned char *needle,
    size_t needle_len,
    int ignore_case);
```

Returns a pointer to the first match inside `haystack`, or `NULL`. An empty needle matches at the beginning. Case folding is ASCII-only. For nonzero lengths, pointers must refer to readable memory. The function follows the System V AMD64 ABI and has no libc dependencies.

Link the static library:

```sh
gcc -Iinclude your_program.c build/libvantasift.a -o your_program
```

## Verification and benchmark

```sh
make test
make benchmark
```

The test suite runs 30,000 deterministic differential cases against a reference matcher, targeted binary and boundary cases, and CLI integration tests. GitHub Actions builds with GCC at `-O2` and `-O3`, builds and tests with Clang at `-O2`, checks the exported symbol, and runs the search harness under AddressSanitizer and UndefinedBehaviorSanitizer.

The benchmark harness generates two 64 MiB binary corpora with the match at EOF, records platform / CPU / compiler / grep versions, performs one warm-up and 21 measured runs, and reports p50/p99 latency, minimum, and p50/p99 MiB/s for VantaSift and GNU grep. The p99 is the slowest of 21 samples, a local tail estimate rather than a production SLO percentile. The measured interval includes process startup and file scanning; corpus generation is outside the timed interval. Run `python3 bench/benchmark.py --size-mib 256 --warmups 2 --repeats 9` for a larger sample. Results are local measurements, not universal performance claims.

## Scope

- Linux x86-64 only: System V AMD64 ABI and ELF toolchain.
- CLI matching is literal and line-oriented; the library searches arbitrary byte spans.
- CLI patterns cannot contain NUL because they are passed as arguments.
- Case folding is ASCII-only, not Unicode or locale-aware.
- This is not a regular-expression engine or a full GNU grep replacement.

## License

AGPL-3.0-only. See [LICENSE](LICENSE). Commercial licensing is available under a separate signed agreement; see [COMMERCIAL.md](COMMERCIAL.md).
