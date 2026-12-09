# VANTASIFT

**Literal byte search. x86-64 Assembly engine. Streaming CLI.**\n\nCurrent release: `1.1.0`.

VantaSift is a dependency-free search utility for Linux on x86-64. Its matching
engine is written in GNU Assembly. Multi-byte patterns use Boyer–Moore–Horspool;
single-byte, case-sensitive searches use an SSE2 scan (SSE2 is baseline on
x86-64). The C layer handles argument parsing, streaming input, and output; it
does not perform the actual pattern search.

## Features

- Streams input one line at a time; it does not load an entire file into RAM.
- Byte-oriented search supports embedded NUL and high-bit bytes in haystacks.
- SSE2 acceleration for single-byte, case-sensitive patterns.
- Boyer–Moore–Horspool for multi-byte patterns with a compact 256-byte skip table.
- ASCII case-insensitive matching, line numbers, inversion, counts, file listing,
  and quiet mode.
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

The executable is `build/vanta-sift`; the static library is
`build/libvantasift.a`.

## Usage

```sh
build/vanta-sift 'connection refused' server.log
build/vanta-sift -in 'timeout' app.log
build/vanta-sift -ic 'ERROR' *.log
build/vanta-sift -v 'healthcheck' service.log
journalctl -b | build/vanta-sift -in 'failed' -
build/vanta-sift -l 'panic' /var/log/*.log
if build/vanta-sift -q 'ready' service.log; then echo 'service is ready'; fi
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

Options may be combined (`-in`). Use `--` before a pattern beginning with `-`.
With no file argument, VantaSift reads standard input. A file argument of `-`
also means standard input.

## Exit status

- `0`: at least one selected line was found.
- `1`: no selected lines were found.
- `2`: invalid option or input/output error.

## Assembly engine API

```c
#include "vanta_sift.h"

const unsigned char *vanta_find(
    const unsigned char *haystack,
    size_t haystack_len,
    const unsigned char *needle,
    size_t needle_len,
    int ignore_case);
```

Returns a pointer to the first match inside `haystack`, or `NULL`. An empty
needle matches at the beginning. Case folding is ASCII-only. For nonzero
lengths, pointers must refer to readable memory. The function has no libc
dependencies and follows the System V AMD64 ABI.

Link against the static library:

```sh
gcc -Iinclude your_program.c build/libvantasift.a -o your_program
```

## Validation

`make test` runs 30,000 deterministic differential cases against a reference
matcher, targeted binary and boundary cases, and CLI integration tests.
GitHub Actions builds at `-O2` and `-O3`, checks the exported symbol, and runs
the search harness under AddressSanitizer and UndefinedBehaviorSanitizer.

Run `make benchmark` to compare 64 MiB multi-byte and single-byte scans with
GNU grep on generated corpora. The single-byte case exercises the SSE2 path.
Benchmark timings are hardware- and load-dependent; the target is a local
comparison, not a universal performance claim. CLI memory use is proportional
to the longest input line, not the total file size.

## Scope

- Linux x86-64 only: System V AMD64 ABI and ELF toolchain.
- CLI matching is literal and line-oriented; the library searches arbitrary
  byte spans.
- CLI patterns cannot contain NUL because they are passed as arguments.
- Case folding is ASCII-only, not Unicode or locale-aware.
- This is not a regular-expression engine or a full GNU grep replacement.

## License

MIT. See [LICENSE](LICENSE).
