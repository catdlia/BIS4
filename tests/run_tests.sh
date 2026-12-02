#!/bin/sh
# Обов'язкові тести лабораторної роботи 4.
#
#   sh tests/run_tests.sh

dir=$(cd "$(dirname "$0")/.." && pwd)
data="$dir/tests/data"
run="sh $dir/run.sh"

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

# Різні ключі для шифрування і для MAC.
K_ENC=0123456789ABCDEF
K_MAC=133457799BBCDFF1
K_OTHER=FEDCBA9876543210

fail=0

ok() {
    echo "OK       $1"
}

bad() {
    echo "ПОМИЛКА  $1"
    fail=1
}

sha() {
    sha256sum "$1" | cut -d' ' -f1
}

# Інвертує молодший біт байта з номером $2 у файлі $1.
flip_byte() {
    v=$(od -An -tu1 -j"$2" -N1 "$1" | tr -d ' ')
    n=$((v ^ 1))
    printf "$(printf '\\%03o' "$n")" |
        dd of="$1" bs=1 seek="$2" conv=notrunc 2>/dev/null
}

echo "== Тестові вектори =="

if $run test >"$tmp/vectors.txt"; then
    ok "вектори з завдання"
else
    cat "$tmp/vectors.txt"
    bad "вектори з завдання"
fi

echo
echo "== Цикл шифрування і розшифрування (SHA-256) =="

: >"$tmp/empty.bin"
printf 'A' >"$tmp/1byte.bin"
head -c 8 /dev/urandom >"$tmp/8bytes.bin"
head -c 1001 /dev/urandom >"$tmp/8k1.bin"
cp "$data/sample.bmp" "$tmp/image.bmp"
cp "$data/sample.png" "$tmp/image.png"
cp "$data/cyrillic.txt" "$tmp/cyrillic.txt"

for f in empty.bin 1byte.bin 8bytes.bin 8k1.bin \
         image.bmp image.png cyrillic.txt; do
    in="$tmp/$f"

    $run enc $K_ENC "$in" "$in.enc" >/dev/null &&
        $run dec $K_ENC "$in.enc" "$in.dec" >/dev/null

    size=$(wc -c <"$in")
    esize=$(wc -c <"$in.enc")
    expect=$((8 + (size / 8 + 1) * 8))

    if [ "$(sha "$in")" = "$(sha "$in.dec")" ] &&
       [ "$esize" -eq "$expect" ]; then
        ok "$f: $size байт -> $esize байт, sha256 збігається"
    else
        bad "$f"
    fi

    echo "           $(sha "$in")"
done

echo
echo "== MAC =="

f="$tmp/cyrillic.txt"
tag=$($run mac $K_MAC "$f")

echo "MAC = $tag"

if $run verify $K_MAC "$f" "$tag" >/dev/null; then
    ok "правильний MAC -> OK"
else
    bad "правильний MAC не пройшов перевірку"
fi

cp "$f" "$tmp/changed.txt"
flip_byte "$tmp/changed.txt" 100

out=$($run verify $K_MAC "$tmp/changed.txt" "$tag")
code=$?

if [ "$out" = "FAIL" ] && [ "$code" -eq 1 ]; then
    ok "змінено один байт -> FAIL (код 1)"
else
    bad "змінений файл пройшов перевірку"
fi

out=$($run verify $K_OTHER "$f" "$tag")
code=$?

if [ "$out" = "FAIL" ] && [ "$code" -eq 1 ]; then
    ok "чужий ключ -> FAIL (код 1)"
else
    bad "чужий ключ пройшов перевірку"
fi

echo
echo "== Помилки вводу =="

$run enc 0123456789ABCDEE "$f" "$tmp/x" >/dev/null 2>&1

if [ $? -eq 2 ]; then
    ok "ключ з порушеною парністю відхилено"
else
    bad "ключ з порушеною парністю прийнято"
fi

$run enc 0101010101010101 "$f" "$tmp/x" >/dev/null 2>&1

if [ $? -eq 2 ]; then
    ok "слабкий ключ відхилено"
else
    bad "слабкий ключ прийнято"
fi

$run enc 1F011F010E010E01 "$f" "$tmp/x" >/dev/null 2>&1

if [ $? -eq 2 ]; then
    ok "напівслабкий ключ відхилено"
else
    bad "напівслабкий ключ прийнято"
fi

echo
if [ $fail -eq 0 ]; then
    echo "Усі тести пройдено."
else
    echo "Є помилки."
fi

exit $fail
