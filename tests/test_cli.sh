#!/bin/sh
set -eu
BIN=${1:-./build/vanta-sift}
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
printf 'alpha\nBeta\ngamma beta\nlast-without-newline' > "$TMP/a.txt"
printf 'other\nBETA\n' > "$TMP/b.txt"

printf 'Beta\ngamma beta\n' > "$TMP/expected"
"$BIN" -i beta "$TMP/a.txt" > "$TMP/actual"
cmp "$TMP/expected" "$TMP/actual"

printf '2:Beta\n3:gamma beta\n' > "$TMP/expected"
"$BIN" -in beta "$TMP/a.txt" > "$TMP/actual"
cmp "$TMP/expected" "$TMP/actual"

printf '2\n' > "$TMP/expected"
"$BIN" -ic beta "$TMP/a.txt" > "$TMP/actual"
cmp "$TMP/expected" "$TMP/actual"

printf 'alpha\nlast-without-newline\n' > "$TMP/expected"
"$BIN" -iv beta "$TMP/a.txt" > "$TMP/actual"
cmp "$TMP/expected" "$TMP/actual"

"$BIN" -il beta "$TMP/a.txt" "$TMP/b.txt" > "$TMP/actual"
printf '%s\n%s\n' "$TMP/a.txt" "$TMP/b.txt" > "$TMP/expected"
cmp "$TMP/expected" "$TMP/actual"

printf 'stdin beta\n' | "$BIN" beta - > "$TMP/actual"
printf 'stdin beta\n' > "$TMP/expected"
cmp "$TMP/expected" "$TMP/actual"

if "$BIN" missing "$TMP/a.txt" >/dev/null; then
    echo 'expected exit status 1 for no matches' >&2
    exit 1
else
    status=$?
    [ "$status" -eq 1 ]
fi
if "$BIN" beta "$TMP/does-not-exist" >/dev/null 2>&1; then
    echo 'expected exit status 2 for read error' >&2
    exit 1
else
    status=$?
    [ "$status" -eq 2 ]
fi
"$BIN" -q beta "$TMP/a.txt"
if "$BIN" -q missing "$TMP/a.txt"; then
    echo 'quiet mode returned success without a match' >&2
    exit 1
else
    status=$?
    [ "$status" -eq 1 ]
fi

# Empty patterns match every input line, including empty lines.
printf 'first\\n\\nthird\\n' | "$BIN" '' - > "$TMP/actual"
printf 'first\\n\\nthird\\n' > "$TMP/expected"
cmp "$TMP/expected" "$TMP/actual"

# A leading-dash pattern is accepted after the option terminator.
printf '%s\\n' '-alpha' 'beta' > "$TMP/a.txt"
"$BIN" -- '-a' "$TMP/a.txt" > "$TMP/actual"
printf '%s\\n' '-alpha' > "$TMP/expected"
cmp "$TMP/expected" "$TMP/actual"

# The CLI remains byte-oriented when the input line contains NUL.
printf 'prefix\\000needle\\nsuffix\\n' > "$TMP/binary.txt"
"$BIN" needle "$TMP/binary.txt" > "$TMP/actual"
printf 'prefix\\000needle\\n' > "$TMP/expected"
cmp "$TMP/expected" "$TMP/actual"
"$BIN" --version | grep -Fx 'vanta-sift 1.1.0' >/dev/null
"$BIN" --help >/dev/null
echo 'CLI integration tests passed'
