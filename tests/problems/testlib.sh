show_output_mismatch()
{
    label=$1
    expected=$2
    actual=$3

    {
        printf 'Output mismatch: %s\n' "$label"
        printf '\nExpected output (visible line endings):\n'
        sed -n 'l' "$expected"
        printf '\nActual output (visible line endings):\n'
        sed -n 'l' "$actual"
        if command -v diff >/dev/null 2>&1; then
            printf '\nUnified diff:\n'
            diff -u "$expected" "$actual" || true
        fi
    } >&2
}

assert_output()
{
    label=$1
    expected=$2
    actual=$3

    if ! cmp -s "$expected" "$actual"; then
        show_output_mismatch "$label" "$expected" "$actual"
        exit 1
    fi
}
