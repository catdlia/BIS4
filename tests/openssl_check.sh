#!/bin/sh
# Звірка власної реалізації з бібліотечним DES з OpenSSL
# (legacy-провайдер) на випадкових ключах і файлах.
# Бібліотека використовується лише для перевірки.
#
#   sh tests/openssl_check.sh [кількість_ітерацій]

dir=$(cd "$(dirname "$0")/.." && pwd)
run="sh $dir/run.sh"
n=${1:-200}

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

ossl="openssl enc -provider legacy -provider default"

hex() {
    od -An -tx1 | tr -d ' \n'
}

fail=0
i=0

while [ "$i" -lt "$n" ]; do
    i=$((i + 1))

    key=$($run genkey)
    size=$(( $(od -An -tu2 -N2 /dev/urandom) % 200 ))
    head -c "$size" /dev/urandom >"$tmp/in"

    # Шифрування: IV беремо з нашого файлу.
    $run enc "$key" "$tmp/in" "$tmp/out" >/dev/null
    iv=$(head -c 8 "$tmp/out" | hex)
    tail -c +9 "$tmp/out" >"$tmp/body"

    $ossl -des-cbc -K "$key" -iv "$iv" \
        -in "$tmp/in" -out "$tmp/ref"

    if ! cmp -s "$tmp/body" "$tmp/ref"; then
        echo "ПОМИЛКА enc: ключ $key, довжина $size"
        fail=1
    fi

    # Розшифрування нашим файлом через OpenSSL.
    $ossl -d -des-cbc -K "$key" -iv "$iv" \
        -in "$tmp/body" -out "$tmp/back"

    if ! cmp -s "$tmp/in" "$tmp/back"; then
        echo "ПОМИЛКА dec: ключ $key, довжина $size"
        fail=1
    fi

    # MAC: останній блок CBC з нульовим IV.
    tag=$($run mac "$key" "$tmp/in")

    $ossl -des-cbc -K "$key" -iv 0000000000000000 \
        -in "$tmp/in" -out "$tmp/mac"

    ref=$(tail -c 8 "$tmp/mac" | hex | tr a-f A-F)

    if [ "$tag" != "$ref" ]; then
        echo "ПОМИЛКА mac: ключ $key, довжина $size"
        fail=1
    fi

    # Один блок (режим block) проти DES-ECB без доповнення.
    blk=$(head -c 8 /dev/urandom | hex)
    mine=$($run block "$key" "$blk" | tail -1 | cut -d' ' -f2)

    ref=$(printf '%s' "$blk" | xxd -r -p |
        $ossl -des-ecb -nopad -K "$key" | hex | tr a-f A-F)

    if [ "$mine" != "$ref" ]; then
        echo "ПОМИЛКА block: ключ $key, блок $blk"
        fail=1
    fi
done

if [ $fail -eq 0 ]; then
    echo "Звірка з OpenSSL: $n ітерацій, розбіжностей немає."
else
    echo "Є розбіжності."
fi

exit $fail
