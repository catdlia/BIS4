#!/bin/sh
# Сценарій Encrypt-then-MAC з двома різними ключами:
# спершу шифруємо, потім рахуємо MAC від зашифрованого
# файлу. Одержувач спершу перевіряє MAC, потім розшифровує.
#
#   sh tests/etm.sh

dir=$(cd "$(dirname "$0")/.." && pwd)
run="sh $dir/run.sh"

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

cp "$dir/tests/data/cyrillic.txt" "$tmp/message.txt"

K_ENC=$($run genkey)
K_MAC=$($run genkey)

echo "Ключ шифрування K1 = $K_ENC"
echo "Ключ MAC        K2 = $K_MAC"

echo
echo "== Відправник =="
echo "1) шифруємо повідомлення ключем K1"
$run enc "$K_ENC" "$tmp/message.txt" "$tmp/message.enc"

echo "2) MAC від зашифрованого файлу (IV + шифротекст) ключем K2"
tag=$($run mac "$K_MAC" "$tmp/message.enc")
echo "   TAG = $tag"

echo
echo "== Одержувач: файл не пошкоджено =="
echo "3) перевірка MAC"
if $run verify "$K_MAC" "$tmp/message.enc" "$tag"; then
    echo "4) MAC правильний, розшифровуємо"
    $run dec "$K_ENC" "$tmp/message.enc" "$tmp/message.dec"

    if cmp -s "$tmp/message.txt" "$tmp/message.dec"; then
        echo "   розшифрований файл збігається з вихідним"
    else
        echo "   ПОМИЛКА: файли різні"
    fi
fi

echo
echo "== Одержувач: у каналі змінено один байт =="
cp "$tmp/message.enc" "$tmp/tampered.enc"

# Інвертуємо молодший біт байта з номером 40.
v=$(od -An -tu1 -j40 -N1 "$tmp/tampered.enc" | tr -d ' ')
printf "$(printf '\\%03o' $((v ^ 1)))" |
    dd of="$tmp/tampered.enc" bs=1 seek=40 conv=notrunc 2>/dev/null

echo "3) перевірка MAC"
if $run verify "$K_MAC" "$tmp/tampered.enc" "$tag"; then
    echo "4) MAC правильний, розшифровуємо"
else
    echo "4) MAC не збігається, файл відкидаємо без розшифрування"
fi
