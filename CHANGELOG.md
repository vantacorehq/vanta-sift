# Changelog

## 1.1.0 — 2026-12-09

- Added an SSE2 fast path for single-byte, case-sensitive searches.
- Kept Boyer–Moore–Horspool for multi-byte patterns and case-insensitive searches.
- Added differential regression coverage for SIMD lane broadcasts and boundary tails.
- Expanded CLI integration coverage for empty patterns, leading-dash patterns, and NUL-containing input.

## 1.0.0 — 2026-12-09

- Initial release of the x86-64 Assembly Boyer–Moore–Horspool search engine.
- Added streaming CLI with case-insensitive, line-number, invert, count,
  files-with-matches, and quiet modes.
- Added public C API, static library, Makefile install targets, manual page,
  deterministic differential tests, CLI integration tests, and CI.
