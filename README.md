# Лабораторна робота 4

Шифрування файлів і код автентичності повідомлення (CBC-MAC) на основі DES.
Ядро DES (перестановки, S-блоки, розклад ключа, 16 раундів Фейстеля),
режим CBC, доповнення PKCS#7 і CBC-MAC написані самостійно у `lab4.cpp`.

Мова: C++17. `run.sh` сам збирає програму в `build/lab4`.

## Основні режими

    sh run.sh enc KEYHEX вхідний_файл вихідний_файл
    sh run.sh dec KEYHEX вхідний_файл вихідний_файл
    sh run.sh mac KEYHEX вхідний_файл
    sh run.sh verify KEYHEX вхідний_файл TAGHEX
    sh run.sh                         # інтерактивний режим, ключ без показу

- ключ: 16 hex-символів, у кожному байті непарна кількість одиниць
  (молодший біт - біт парності); слабкі й напівслабкі ключі відхиляються;
- `enc`: вихідний файл = IV (8 байтів) || шифротекст CBC, IV випадковий;
- `mac`: CBC з нульовим IV, MAC - останній блок, друкується 16 hex-символів;
- `verify` друкує `OK` (код 0) або `FAIL` (код 1); інші помилки мають код 2;
- доповнення PKCS#7 скрізь, для довжини, кратної 8, додається цілий блок.

## Допоміжні режими

    sh run.sh genkey                  # випадковий ключ з правильною парністю
    sh run.sh test                    # тестові вектори з завдання
    sh run.sh block KEYHEX DATAHEX [dec]   # один блок, ключі раундів, L і R
    sh run.sh cbc KEYHEX IVHEX файл        # CBC із заданим IV (без запису IV)
    sh run.sh avalanche [N] [файл.csv]     # лавинний ефект
    sh run.sh cbcerr                  # поширення помилки в CBC
    sh run.sh ecb файл.bmp ecb.bmp cbc.bmp # ECB проти CBC
    sh run.sh keyprops                # властивості ключа DES
    sh run.sh brute                   # оцінка перебору 2^56 ключів
    sh run.sh forge                   # підробка CBC-MAC і захист

## Тести

    sh tests/run_tests.sh             # обов'язкові тести (SHA-256, MAC)
    sh tests/etm.sh                   # сценарій Encrypt-then-MAC
    sh tests/openssl_check.sh [N]     # звірка з openssl (legacy-провайдер)
    python3 tests/make_images.py      # створення tests/data/sample.bmp/png
