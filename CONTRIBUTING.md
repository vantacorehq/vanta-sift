# Contributing

## Requirements

- Linux x86-64 (System V AMD64 ABI)
- GCC or Clang, GNU binutils, GNU Make
- POSIX environment for CLI integration tests

## Checks

```sh
make clean all
make test
```

The assembly routine is compared against a simple reference implementation
over deterministic randomized inputs. Add regression cases for correctness
changes. Do not weaken compiler warnings or remove CI checks to make a change
pass.

## Scope

The API is byte-oriented. Case folding is ASCII-only; Unicode normalization
and locale-sensitive matching are outside its scope. Keep the assembly routine
free of libc dependencies and preserve the System V AMD64 calling convention.
