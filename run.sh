#!/bin/sh
# Збирає lab4.cpp (якщо ще не зібрано або код змінився)
# і запускає програму з тими самими аргументами.
#
#   sh run.sh enc KEYHEX вхідний_файл вихідний_файл
#   sh run.sh dec KEYHEX вхідний_файл вихідний_файл
#   sh run.sh mac KEYHEX вхідний_файл
#   sh run.sh verify KEYHEX вхідний_файл TAGHEX
#   sh run.sh                       (інтерактивний режим)
#
# Допоміжні режими: genkey, test, block, cbc, avalanche,
# cbcerr, ecb, keyprops, brute, forge (див. README.md).

dir=$(cd "$(dirname "$0")" && pwd)
src="$dir/lab4.cpp"
bin="$dir/build/lab4"

cxx=${CXX:-c++}
command -v "$cxx" >/dev/null 2>&1 || cxx=g++

if [ ! -x "$bin" ] || [ -n "$(find "$src" -newer "$bin")" ]; then
    mkdir -p "$dir/build" || exit 2
    # Повідомлення компілятора йдуть у stderr, щоб не
    # потрапити у вивід режимів mac і verify.
    "$cxx" -std=c++17 -O2 -o "$bin" "$src" 1>&2 || exit 2
fi

exec "$bin" "$@"
