#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <iomanip>
#include <sstream>
#include <functional>
#include <cmath>
#include <chrono>
#include <thread>
#include <fstream>
#include <iterator>
#include <random>
#include <unordered_set>
#include <unistd.h>
#include <termios.h>

using Bytes = std::vector<unsigned char>;

// Блок DES (64 біти) лежить в uint64_t.
using Block = std::uint64_t;

// Таблиці з FIPS 46-3. Біти нумеруються з 1,
// зліва направо (старший біт має номер 1).

// Початкова перестановка.
constexpr int IP[64] = {
    58, 50, 42, 34, 26, 18, 10, 2,
    60, 52, 44, 36, 28, 20, 12, 4,
    62, 54, 46, 38, 30, 22, 14, 6,
    64, 56, 48, 40, 32, 24, 16, 8,
    57, 49, 41, 33, 25, 17, 9, 1,
    59, 51, 43, 35, 27, 19, 11, 3,
    61, 53, 45, 37, 29, 21, 13, 5,
    63, 55, 47, 39, 31, 23, 15, 7
};

// Кінцева перестановка (обернена до IP).
constexpr int FP[64] = {
    40, 8, 48, 16, 56, 24, 64, 32,
    39, 7, 47, 15, 55, 23, 63, 31,
    38, 6, 46, 14, 54, 22, 62, 30,
    37, 5, 45, 13, 53, 21, 61, 29,
    36, 4, 44, 12, 52, 20, 60, 28,
    35, 3, 43, 11, 51, 19, 59, 27,
    34, 2, 42, 10, 50, 18, 58, 26,
    33, 1, 41, 9, 49, 17, 57, 25
};

// Розширення R з 32 до 48 бітів.
constexpr int E[48] = {
    32, 1, 2, 3, 4, 5,
    4, 5, 6, 7, 8, 9,
    8, 9, 10, 11, 12, 13,
    12, 13, 14, 15, 16, 17,
    16, 17, 18, 19, 20, 21,
    20, 21, 22, 23, 24, 25,
    24, 25, 26, 27, 28, 29,
    28, 29, 30, 31, 32, 1
};

// Перестановка після S-блоків.
constexpr int P[32] = {
    16, 7, 20, 21, 29, 12, 28, 17,
    1, 15, 23, 26, 5, 18, 31, 10,
    2, 8, 24, 14, 32, 27, 3, 9,
    19, 13, 30, 6, 22, 11, 4, 25
};

// Вибір ключа: 64 біти -> 56 (біти парності відкидаються).
constexpr int PC1[56] = {
    57, 49, 41, 33, 25, 17, 9,
    1, 58, 50, 42, 34, 26, 18,
    10, 2, 59, 51, 43, 35, 27,
    19, 11, 3, 60, 52, 44, 36,
    63, 55, 47, 39, 31, 23, 15,
    7, 62, 54, 46, 38, 30, 22,
    14, 6, 61, 53, 45, 37, 29,
    21, 13, 5, 28, 20, 12, 4
};

// Вибір раундового ключа: 56 бітів -> 48.
constexpr int PC2[48] = {
    14, 17, 11, 24, 1, 5,
    3, 28, 15, 6, 21, 10,
    23, 19, 12, 4, 26, 8,
    16, 7, 27, 20, 13, 2,
    41, 52, 31, 37, 47, 55,
    30, 40, 51, 45, 33, 48,
    44, 49, 39, 56, 34, 53,
    46, 42, 50, 36, 29, 32
};

// Зсуви C і D у кожному раунді.
constexpr int SHIFTS[16] = {
    1, 1, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 1
};

// S-блоки: рядок = крайні біти, стовпець = середні 4.
constexpr std::uint8_t SBOX[8][64] = {
    {
        14, 4, 13, 1, 2, 15, 11, 8, 3, 10, 6, 12, 5, 9, 0, 7,
        0, 15, 7, 4, 14, 2, 13, 1, 10, 6, 12, 11, 9, 5, 3, 8,
        4, 1, 14, 8, 13, 6, 2, 11, 15, 12, 9, 7, 3, 10, 5, 0,
        15, 12, 8, 2, 4, 9, 1, 7, 5, 11, 3, 14, 10, 0, 6, 13
    },
    {
        15, 1, 8, 14, 6, 11, 3, 4, 9, 7, 2, 13, 12, 0, 5, 10,
        3, 13, 4, 7, 15, 2, 8, 14, 12, 0, 1, 10, 6, 9, 11, 5,
        0, 14, 7, 11, 10, 4, 13, 1, 5, 8, 12, 6, 9, 3, 2, 15,
        13, 8, 10, 1, 3, 15, 4, 2, 11, 6, 7, 12, 0, 5, 14, 9
    },
    {
        10, 0, 9, 14, 6, 3, 15, 5, 1, 13, 12, 7, 11, 4, 2, 8,
        13, 7, 0, 9, 3, 4, 6, 10, 2, 8, 5, 14, 12, 11, 15, 1,
        13, 6, 4, 9, 8, 15, 3, 0, 11, 1, 2, 12, 5, 10, 14, 7,
        1, 10, 13, 0, 6, 9, 8, 7, 4, 15, 14, 3, 11, 5, 2, 12
    },
    {
        7, 13, 14, 3, 0, 6, 9, 10, 1, 2, 8, 5, 11, 12, 4, 15,
        13, 8, 11, 5, 6, 15, 0, 3, 4, 7, 2, 12, 1, 10, 14, 9,
        10, 6, 9, 0, 12, 11, 7, 13, 15, 1, 3, 14, 5, 2, 8, 4,
        3, 15, 0, 6, 10, 1, 13, 8, 9, 4, 5, 11, 12, 7, 2, 14
    },
    {
        2, 12, 4, 1, 7, 10, 11, 6, 8, 5, 3, 15, 13, 0, 14, 9,
        14, 11, 2, 12, 4, 7, 13, 1, 5, 0, 15, 10, 3, 9, 8, 6,
        4, 2, 1, 11, 10, 13, 7, 8, 15, 9, 12, 5, 6, 3, 0, 14,
        11, 8, 12, 7, 1, 14, 2, 13, 6, 15, 0, 9, 10, 4, 5, 3
    },
    {
        12, 1, 10, 15, 9, 2, 6, 8, 0, 13, 3, 4, 14, 7, 5, 11,
        10, 15, 4, 2, 7, 12, 9, 5, 6, 1, 13, 14, 0, 11, 3, 8,
        9, 14, 15, 5, 2, 8, 12, 3, 7, 0, 4, 10, 1, 13, 11, 6,
        4, 3, 2, 12, 9, 5, 15, 10, 11, 14, 1, 7, 6, 0, 8, 13
    },
    {
        4, 11, 2, 14, 15, 0, 8, 13, 3, 12, 9, 7, 5, 10, 6, 1,
        13, 0, 11, 7, 4, 9, 1, 10, 14, 3, 5, 12, 2, 15, 8, 6,
        1, 4, 11, 13, 12, 3, 7, 14, 10, 15, 6, 8, 0, 5, 9, 2,
        6, 11, 13, 8, 1, 4, 10, 7, 9, 5, 0, 15, 14, 2, 3, 12
    },
    {
        13, 2, 8, 4, 6, 15, 11, 1, 10, 9, 3, 14, 5, 0, 12, 7,
        1, 15, 13, 8, 10, 3, 7, 4, 12, 5, 6, 11, 0, 14, 9, 2,
        7, 11, 4, 1, 9, 12, 14, 2, 0, 6, 10, 13, 15, 3, 5, 8,
        2, 1, 14, 7, 4, 10, 8, 13, 15, 12, 9, 0, 3, 5, 6, 11
    }
};

// Перестановка за таблицею: з inBits бітів вхідного
// значення беремо outBits бітів у порядку таблиці.
Block permute(
    Block in,
    const int* table,
    int outBits,
    int inBits
) {
    Block out = 0;

    for (int i = 0; i < outBits; ++i) {
        out <<= 1;
        out |= (in >> (inBits - table[i])) & 1;
    }

    return out;
}

// Число у шістнадцятковому вигляді, рівно digits символів.
std::string toHex(Block v, int digits = 16) {
    const char* hex = "0123456789ABCDEF";
    std::string s(static_cast<std::size_t>(digits), '0');

    for (int i = digits - 1; i >= 0; --i) {
        s[static_cast<std::size_t>(i)] = hex[v & 0xF];
        v >>= 4;
    }

    return s;
}

// Розклад ключа: C0, D0 з PC1, потім 16 зсувів
// і вибір 48 бітів через PC2.
struct KeySchedule {
    std::array<std::uint32_t, 17> c{}, d{};
    std::array<Block, 16> k{};
};

std::uint32_t rotl28(std::uint32_t x, int n) {
    return ((x << n) | (x >> (28 - n))) & 0x0FFFFFFF;
}

KeySchedule makeSchedule(Block key) {
    KeySchedule ks;

    Block cd = permute(key, PC1, 56, 64);

    ks.c[0] = static_cast<std::uint32_t>(cd >> 28);
    ks.d[0] = static_cast<std::uint32_t>(cd & 0x0FFFFFFF);

    for (int i = 1; i <= 16; ++i) {
        ks.c[i] = rotl28(ks.c[i - 1], SHIFTS[i - 1]);
        ks.d[i] = rotl28(ks.d[i - 1], SHIFTS[i - 1]);

        Block joined =
            (static_cast<Block>(ks.c[i]) << 28) | ks.d[i];

        ks.k[i - 1] = permute(joined, PC2, 48, 56);
    }

    return ks;
}

// Функція Фейстеля: E, XOR з раундовим ключем,
// вісім S-блоків, перестановка P.
std::uint32_t feistel(std::uint32_t r, Block k) {
    Block x = permute(r, E, 48, 32) ^ k;
    std::uint32_t out = 0;

    for (int i = 0; i < 8; ++i) {
        int six = static_cast<int>((x >> (42 - 6 * i)) & 0x3F);
        int row = ((six >> 4) & 2) | (six & 1);
        int col = (six >> 1) & 0xF;

        out = (out << 4) | SBOX[i][row * 16 + col];
    }

    return static_cast<std::uint32_t>(
        permute(out, P, 32, 32)
    );
}

// Проміжні значення для виведення: L і R після IP
// (індекс 0) і після кожного з 16 раундів.
struct RoundTrace {
    std::array<std::uint32_t, 17> l{}, r{};
};

// Один блок DES. Для розшифрування ті самі раунди
// з ключами в зворотному порядку.
Block desBlock(
    const KeySchedule& ks,
    Block in,
    bool decrypt,
    RoundTrace* trace = nullptr
) {
    Block t = permute(in, IP, 64, 64);

    std::uint32_t l = static_cast<std::uint32_t>(t >> 32);
    std::uint32_t r = static_cast<std::uint32_t>(t);

    if (trace) {
        trace->l[0] = l;
        trace->r[0] = r;
    }

    for (int i = 0; i < 16; ++i) {
        Block k = decrypt ? ks.k[15 - i] : ks.k[i];

        std::uint32_t next = l ^ feistel(r, k);

        l = r;
        r = next;

        if (trace) {
            trace->l[i + 1] = l;
            trace->r[i + 1] = r;
        }
    }

    // Після 16-го раунду L і R міняються місцями.
    Block pre = (static_cast<Block>(r) << 32) | l;

    return permute(pre, FP, 64, 64);
}

// Шістнадцяткові рядки <-> байти.
Bytes parseHex(const std::string& s) {
    if (s.size() % 2 != 0)
        throw std::invalid_argument(
            "Непарна кількість шістнадцяткових символів."
        );

    Bytes out;

    for (std::size_t i = 0; i < s.size(); i += 2) {
        int v = 0;

        for (std::size_t j = i; j < i + 2; ++j) {
            char ch = s[j];
            v <<= 4;

            if (ch >= '0' && ch <= '9')
                v |= ch - '0';
            else if (ch >= 'a' && ch <= 'f')
                v |= ch - 'a' + 10;
            else if (ch >= 'A' && ch <= 'F')
                v |= ch - 'A' + 10;
            else
                throw std::invalid_argument(
                    "У шістнадцятковому рядку є зайві "
                    "символи."
                );
        }

        out.push_back(static_cast<unsigned char>(v));
    }

    return out;
}

// Вісім байтів (старший перший) -> Block.
Block loadBlock(const unsigned char* p) {
    Block v = 0;

    for (int i = 0; i < 8; ++i)
        v = (v << 8) | p[i];

    return v;
}

void storeBlock(Block v, unsigned char* p) {
    for (int i = 7; i >= 0; --i) {
        p[i] = static_cast<unsigned char>(v & 0xFF);
        v >>= 8;
    }
}

// Рівно 16 шістнадцяткових символів -> Block.
Block blockFromHex(const std::string& s) {
    if (s.size() != 16)
        throw std::invalid_argument(
            "Потрібно рівно 16 шістнадцяткових символів."
        );

    Bytes b = parseHex(s);

    return loadBlock(b.data());
}

// Підпис виду "K1 " / "K16" для вирівнювання стовпців.
std::string label(const char* name, int i) {
    std::string s = name + std::to_string(i);

    while (s.size() < 3)
        s += ' ';

    return s;
}

void printBin(Block v, int bits, int group) {
    for (int i = bits - 1; i >= 0; --i) {
        std::cout << ((v >> i) & 1);

        if (i % group == 0 && i != 0)
            std::cout << ' ';
    }
}

// Режим block: один блок без IV і доповнення.
// Друкує розклад ключа та L, R після кожного раунду.
void blockMode(
    Block key,
    Block data,
    bool decrypt
) {
    KeySchedule ks = makeSchedule(key);
    RoundTrace tr;

    Block out = desBlock(ks, data, decrypt, &tr);

    std::cout
        << "Ключ:  " << toHex(key)
        << "\nВхід:  " << toHex(data)
        << (decrypt ? " (розшифрування)" : " (шифрування)")
        << "\n\nРозклад ключа\n"
        << "C0 = " << toHex(ks.c[0], 7)
        << ", D0 = " << toHex(ks.d[0], 7) << '\n';

    for (int i = 1; i <= 16; ++i) {
        std::cout
            << label("K", i) << " = "
            << toHex(ks.k[i - 1], 12)
            << "  " << label("C", i) << " = "
            << toHex(ks.c[i], 7)
            << "  " << label("D", i) << " = "
            << toHex(ks.d[i], 7)
            << "  ";

        printBin(ks.k[i - 1], 48, 6);
        std::cout << '\n';
    }

    std::cout
        << "\nРаунди (для розшифрування ключі беруться "
           "у зворотному порядку)\n"
        << "після IP: L0 = " << toHex(tr.l[0], 8)
        << ", R0 = " << toHex(tr.r[0], 8) << '\n';

    for (int i = 1; i <= 16; ++i) {
        std::cout
            << "раунд " << std::setw(2) << i
            << ": L = " << toHex(tr.l[i], 8)
            << ", R = " << toHex(tr.r[i], 8) << '\n';
    }

    std::cout
        << "\nРезультат: " << toHex(out) << '\n';
}

// Доповнення PKCS#7: додаємо n байтів зі значенням n,
// n = 1..8. Якщо довжина кратна 8, додається цілий блок.
Bytes padPkcs7(Bytes data) {
    std::size_t n = 8 - data.size() % 8;

    data.insert(data.end(), n, static_cast<unsigned char>(n));

    return data;
}

Bytes unpadPkcs7(Bytes data) {
    if (data.empty() || data.size() % 8 != 0)
        throw std::runtime_error(
            "Довжина даних не кратна 8 байтам."
        );

    unsigned char n = data.back();

    if (n < 1 || n > 8)
        throw std::runtime_error(
            "Неправильне доповнення: хибний ключ "
            "або пошкоджений файл."
        );

    for (std::size_t i = data.size() - n; i < data.size(); ++i) {
        if (data[i] != n)
            throw std::runtime_error(
                "Неправильне доповнення: хибний ключ "
                "або пошкоджений файл."
            );
    }

    data.resize(data.size() - n);

    return data;
}

// CBC: C_i = E(P_i xor C_{i-1}), C_0 = IV.
// Довжина даних має бути кратною 8 (доповнення робить
// той, хто викликає).
Bytes cbcEncrypt(
    const KeySchedule& ks,
    Block iv,
    const Bytes& data
) {
    if (data.size() % 8 != 0)
        throw std::invalid_argument(
            "CBC: довжина не кратна 8."
        );

    Bytes out(data.size());
    Block prev = iv;

    for (std::size_t pos = 0; pos < data.size(); pos += 8) {
        Block p = loadBlock(&data[pos]);

        prev = desBlock(ks, p ^ prev, false);
        storeBlock(prev, &out[pos]);
    }

    return out;
}

// P_i = D(C_i) xor C_{i-1}.
Bytes cbcDecrypt(
    const KeySchedule& ks,
    Block iv,
    const Bytes& data
) {
    if (data.size() % 8 != 0)
        throw std::invalid_argument(
            "CBC: довжина не кратна 8."
        );

    Bytes out(data.size());
    Block prev = iv;

    for (std::size_t pos = 0; pos < data.size(); pos += 8) {
        Block c = loadBlock(&data[pos]);

        storeBlock(desBlock(ks, c, true) ^ prev, &out[pos]);
        prev = c;
    }

    return out;
}

Bytes toBytes(const std::string& s) {
    return Bytes(s.begin(), s.end());
}

Bytes readFile(const std::string& name) {
    std::ifstream in(name, std::ios::binary);

    if (!in)
        throw std::runtime_error(
            "Не вдалося відкрити файл " + name
        );

    return Bytes(
        std::istreambuf_iterator<char>(in),
        std::istreambuf_iterator<char>()
    );
}

void writeFile(
    const std::string& name,
    const Bytes& data
) {
    std::ofstream out(name, std::ios::binary);

    if (!out)
        throw std::runtime_error(
            "Не вдалося створити файл " + name
        );

    for (unsigned char b : data)
        out.put(static_cast<char>(b));
}

// CBC-MAC: нульовий IV, доповнення PKCS#7,
// тегом є останній блок шифротексту.
Block cbcMac(const KeySchedule& ks, const Bytes& data) {
    Bytes padded = padPkcs7(data);
    Block tag = 0;

    for (std::size_t pos = 0; pos < padded.size(); pos += 8) {
        Block p = loadBlock(&padded[pos]);

        tag = desBlock(ks, p ^ tag, false);
    }

    return tag;
}

// Випадковий блок (для IV). Беремо std::random_device,
// а не mt19937: IV має бути непередбачуваним.
Block randomBlock() {
    std::random_device rd;

    return (static_cast<Block>(rd()) << 32) | rd();
}

// Слабкі (перші 4) і напівслабкі (решта 12) ключі DES
// разом з бітами парності.
constexpr Block WEAK_KEYS[16] = {
    0x0101010101010101ULL, 0xFEFEFEFEFEFEFEFEULL,
    0xE0E0E0E0F1F1F1F1ULL, 0x1F1F1F1F0E0E0E0EULL,
    0x01FE01FE01FE01FEULL, 0xFE01FE01FE01FE01ULL,
    0x1FE01FE00EF10EF1ULL, 0xE01FE01FF10EF10EULL,
    0x01E001E001F101F1ULL, 0xE001E001F101F101ULL,
    0x1FFE1FFE0EFE0EFEULL, 0xFE1FFE1FFE0EFE0EULL,
    0x011F011F010E010EULL, 0x1F011F010E010E01ULL,
    0xE0FEE0FEF1FEF1FEULL, 0xFEE0FEE0FEF1FEF1ULL
};

// Молодший біт кожного байта ключа не використовується
// в розкладі, тому при порівнянні його маскуємо.
constexpr Block NO_PARITY = 0xFEFEFEFEFEFEFEFEULL;

// Номери байтів (з 1), де порушена непарна парність.
std::vector<int> badParityBytes(Block key) {
    std::vector<int> bad;

    for (int i = 0; i < 8; ++i) {
        unsigned b = (key >> (56 - 8 * i)) & 0xFF;
        int ones = 0;

        for (; b != 0; b >>= 1)
            ones += b & 1;

        if (ones % 2 == 0)
            bad.push_back(i + 1);
    }

    return bad;
}

// 0 - ключ звичайний, 1 - слабкий, 2 - напівслабкий.
int weakKind(Block key) {
    for (int i = 0; i < 16; ++i) {
        if (((WEAK_KEYS[i] ^ key) & NO_PARITY) == 0)
            return i < 4 ? 1 : 2;
    }

    return 0;
}

// Ключ для enc, dec, mac, verify: 16 hex-символів,
// правильна парність, не слабкий.
Block parseKey(const std::string& hex) {
    Block key = blockFromHex(hex);

    std::vector<int> bad = badParityBytes(key);

    if (!bad.empty()) {
        std::string list;

        for (std::size_t i = 0; i < bad.size(); ++i)
            list += (i ? ", " : "") + std::to_string(bad[i]);

        throw std::invalid_argument(
            "Порушена парність ключа (потрібна непарна "
            "кількість одиниць у кожному байті). "
            "Погані байти: " + list + "."
        );
    }

    int kind = weakKind(key);

    if (kind != 0)
        throw std::invalid_argument(
            kind == 1
                ? "Слабкий ключ DES, його не можна "
                  "використовувати."
                : "Напівслабкий ключ DES, його не можна "
                  "використовувати."
        );

    return key;
}

// Випадковий ключ: 56 випадкових бітів і біт парності
// в кожному байті.
Block randomKey() {
    while (true) {
        Block raw = randomBlock();
        Block key = 0;

        for (int i = 0; i < 8; ++i) {
            unsigned b = (raw >> (8 * i)) & 0xFE;
            int ones = 0;

            for (unsigned t = b; t != 0; t >>= 1)
                ones += t & 1;

            if (ones % 2 == 0)
                b |= 1;

            key |= static_cast<Block>(b) << (8 * i);
        }

        if (weakKind(key) == 0)
            return key;
    }
}

// Формат: IV (8 байтів) || шифротекст CBC.
void encryptFile(
    const KeySchedule& ks,
    const std::string& inName,
    const std::string& outName
) {
    Bytes data = readFile(inName);
    Block iv = randomBlock();

    Bytes body = cbcEncrypt(ks, iv, padPkcs7(data));

    Bytes out(8);
    storeBlock(iv, out.data());
    out.insert(out.end(), body.begin(), body.end());

    writeFile(outName, out);

    std::cout
        << "Зашифровано: " << data.size() << " байт -> "
        << out.size() << " байт (IV + шифротекст)\n";
}

// Якщо файл захищений за схемою Encrypt-then-MAC,
// спершу треба перевірити MAC (режим verify) і лише
// потім викликати розшифрування.
void decryptFile(
    const KeySchedule& ks,
    const std::string& inName,
    const std::string& outName
) {
    Bytes data = readFile(inName);

    if (data.size() < 16 || data.size() % 8 != 0)
        throw std::runtime_error(
            "Файл не схожий на зашифрований: "
            "потрібні IV і щонайменше один блок, "
            "довжина кратна 8."
        );

    Block iv = loadBlock(data.data());
    Bytes body(data.begin() + 8, data.end());

    Bytes plain = unpadPkcs7(cbcDecrypt(ks, iv, body));

    writeFile(outName, plain);

    std::cout
        << "Розшифровано: " << data.size() << " байт -> "
        << plain.size() << " байт\n";
}

// Покрокове виведення ланцюжка CBC для перших блоків.
void printCbcChain(
    const KeySchedule& ks,
    Block iv,
    const Bytes& data,
    std::size_t blocks
) {
    Block prev = iv;

    std::cout << "C0 (IV) = " << toHex(iv) << '\n';

    for (std::size_t i = 0; i < blocks; ++i) {
        Block p = loadBlock(&data[i * 8]);
        Block x = p ^ prev;

        prev = desBlock(ks, x, false);

        std::cout
            << "блок " << i + 1
            << ": P = " << toHex(p)
            << ", P xor C" << i << " = " << toHex(x)
            << ", C = " << toHex(prev) << '\n';
    }
}

bool check(
    const std::string& name,
    const std::string& got,
    const std::string& expected
) {
    bool ok = got == expected;

    std::cout
        << name << "\n  отримано:  " << got
        << "\n  очікувано: " << expected
        << "\n  " << (ok ? "OK" : "ПОМИЛКА") << '\n';

    return ok;
}

// Тестові вектори з завдання.
bool selfTest() {
    bool ok = true;

    const Block key = 0x0123456789ABCDEFULL;
    const Bytes text = toBytes("Now is the time for all ");

    KeySchedule ks1 = makeSchedule(0x133457799BBCDFF1ULL);
    KeySchedule ks = makeSchedule(key);

    ok &= check(
        "1. Один блок DES (ключ 133457799BBCDFF1)",
        toHex(desBlock(ks1, 0x0123456789ABCDEFULL, false)),
        "85E813540F0AB405"
    );

    ok &= check(
        "2. Один блок DES, \"Now is t\"",
        toHex(desBlock(ks, loadBlock(text.data()), false)),
        "3FA40E8A984D4815"
    );

    // 3. Ланцюжок CBC. Блок доповнення в перевірці
    // не бере участі, бо в завданні його немає.
    const Block iv = 0x1234567890ABCDEFULL;

    Bytes enc = cbcEncrypt(ks, iv, padPkcs7(text));

    std::cout << "\nЛанцюжок CBC (IV 1234567890ABCDEF)\n";
    printCbcChain(ks, iv, padPkcs7(text), 3);
    std::cout << '\n';

    std::string got;

    for (int i = 0; i < 3; ++i)
        got += toHex(loadBlock(&enc[i * 8])) + (i < 2 ? " " : "");

    ok &= check(
        "3. CBC, перші 24 байти",
        got,
        "E5C7CDDE872BF27C 43E934008C389C0F "
        "683788499A7C05F6"
    );

    std::cout
        << "  блок доповнення: "
        << toHex(loadBlock(&enc[24])) << '\n';

    Bytes back = unpadPkcs7(cbcDecrypt(ks, iv, enc));

    ok &= check(
        "   розшифрування CBC повертає текст",
        std::string(back.begin(), back.end()),
        "Now is the time for all "
    );

    ok &= check(
        "4. MAC",
        toHex(cbcMac(ks, text)),
        "11B27D834A55577B"
    );

    ok &= check(
        "5. MAC порожнього файлу",
        toHex(cbcMac(ks, Bytes())),
        "086F9A1D74C94D4E"
    );

    std::cout
        << "\nУсі тести: "
        << (ok ? "OK" : "є помилки") << '\n';

    return ok;
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt << std::flush;

    std::string s;

    if (!std::getline(std::cin, s))
        throw std::runtime_error("Введення завершено.");

    return s;
}

// Ввід без показу на екрані (як getpass): на час вводу
// вимикаємо ECHO у терміналі. Якщо stdin не термінал
// (наприклад, ввід з файлу), просто читаємо рядок.
std::string readSecret(const std::string& prompt) {
    termios oldT{};
    bool tty = isatty(STDIN_FILENO)
        && tcgetattr(STDIN_FILENO, &oldT) == 0;

    if (tty) {
        termios newT = oldT;
        newT.c_lflag &= ~static_cast<tcflag_t>(ECHO);
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &newT);
    }

    std::string s;
    std::cout << prompt << std::flush;
    bool got = static_cast<bool>(std::getline(std::cin, s));

    if (tty) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &oldT);
        std::cout << '\n';
    }

    if (!got)
        throw std::runtime_error("Введення завершено.");

    return s;
}

int readChoice(
    const std::string& prompt,
    int minValue,
    int maxValue
) {
    while (true) {
        std::string s = readLine(prompt);

        try {
            std::size_t pos = 0;
            int v = std::stoi(s, &pos);

            if (pos == s.size() && v >= minValue && v <= maxValue)
                return v;
        } catch (const std::exception&) {
        }

        std::cout
            << "Допустимий діапазон: "
            << minValue << ".." << maxValue << '\n';
    }
}

// Інтерактивний режим: ключ вводиться без показу на екрані.
void interactive() {
    while (true) {
        std::cout
            << "\n1. Шифрування файлу\n"
               "2. Розшифрування файлу\n"
               "3. Обчислення MAC\n"
               "4. Перевірка MAC\n"
               "5. Згенерувати ключ\n"
               "6. Тестові вектори\n"
               "0. Вихід\n";

        int choice = readChoice("Оберіть дію: ", 0, 6);

        if (choice == 0)
            break;

        try {
            if (choice == 5) {
                std::cout << toHex(randomKey()) << '\n';

            } else if (choice == 6) {
                selfTest();

            } else if (choice == 1 || choice == 2) {
                KeySchedule ks = makeSchedule(
                    parseKey(readSecret("Ключ (16 hex): "))
                );

                std::string inName = readLine(
                    choice == 1
                        ? "Файл для шифрування: "
                        : "Зашифрований файл: "
                );

                std::string outName =
                    readLine("Вихідний файл: ");

                if (choice == 1)
                    encryptFile(ks, inName, outName);
                else
                    decryptFile(ks, inName, outName);

            } else {
                KeySchedule ks = makeSchedule(
                    parseKey(readSecret("Ключ (16 hex): "))
                );

                std::string name = readLine("Файл: ");
                Block tag = cbcMac(ks, readFile(name));

                if (choice == 3) {
                    std::cout << "MAC = " << toHex(tag) << '\n';
                } else {
                    Block given = blockFromHex(
                        readLine("MAC (16 hex): ")
                    );

                    std::cout
                        << (tag == given ? "OK" : "FAIL")
                        << '\n';
                }
            }

        } catch (const std::exception& e) {
            std::cout << "Помилка: " << e.what() << '\n';
        }
    }
}

// Навчальний PRNG для аналізу (не для ключів): seed
// фіксований, щоб результати можна було відтворити.
using RNG = std::mt19937_64;

int popcount64(Block x) {
    int n = 0;

    for (; x != 0; x &= x - 1)
        ++n;

    return n;
}

using Histogram = std::array<std::uint64_t, 65>;

// Середнє і стандартне відхилення за гістограмою.
void printStats(const Histogram& h) {
    double total = 0, sum = 0, sum2 = 0;
    int lo = 64, hi = 0;

    for (int d = 0; d <= 64; ++d) {
        total += static_cast<double>(h[d]);
        sum += static_cast<double>(h[d]) * d;
        sum2 += static_cast<double>(h[d]) * d * d;

        if (h[d] != 0) {
            lo = std::min(lo, d);
            hi = std::max(hi, d);
        }
    }

    double mean = sum / total;
    double var = sum2 / total - mean * mean;

    std::cout
        << std::fixed << std::setprecision(3)
        << "зразків: " << static_cast<std::uint64_t>(total)
        << ", середнє: " << mean
        << ", σ: " << std::sqrt(var)
        << ", мін: " << lo << ", макс: " << hi << '\n';
}

// Текстова гістограма: скільки зразків змінили d бітів.
void printHistogram(const Histogram& h) {
    std::uint64_t top = 0;

    for (std::uint64_t v : h)
        top = std::max(top, v);

    for (int d = 0; d <= 64; ++d) {
        if (h[d] == 0)
            continue;

        int len = static_cast<int>(h[d] * 50 / top);

        std::cout
            << std::setw(2) << d << " | "
            << std::string(static_cast<std::size_t>(len), '#')
            << ' ' << h[d] << '\n';
    }
}

// Лавинний ефект: змінюємо по одному біту відкритого
// тексту, потім ключа, і рахуємо змінені біти шифротексту.
void avalancheMode(int trials, const std::string& csvName) {
    RNG rng(20261203);

    Histogram hp{}, hk{};
    std::uint64_t parityChanged = 0;

    for (int t = 0; t < trials; ++t) {
        Block key = rng();
        Block pt = rng();

        KeySchedule ks = makeSchedule(key);
        Block c0 = desBlock(ks, pt, false);

        for (int b = 0; b < 64; ++b) {
            Block c1 = desBlock(ks, pt ^ (1ULL << b), false);

            ++hp[popcount64(c0 ^ c1)];
        }

        // Біти ключа: номер біта (з 0) із залишком 0 по
        // модулю 8 - це біти парності, їх пропускаємо
        // в основній вибірці.
        for (int b = 0; b < 64; ++b) {
            KeySchedule k1 = makeSchedule(key ^ (1ULL << b));
            int d = popcount64(c0 ^ desBlock(k1, pt, false));

            if (b % 8 == 0)
                parityChanged += static_cast<std::uint64_t>(d);
            else
                ++hk[d];
        }
    }

    std::cout
        << "Лавинний ефект DES: " << trials
        << " випадкових пар (ключ, відкритий текст)\n"
           "Для біномного розподілу 64 біти з p = 1/2 "
           "очікуємо середнє 32 і σ = 4.\n\n"
           "Зміна одного біта відкритого тексту\n";

    printStats(hp);
    printHistogram(hp);

    std::cout << "\nЗміна одного біта ключа (56 бітів)\n";

    printStats(hk);
    printHistogram(hk);

    std::cout
        << "\nЗміна біта парності ключа: змінилося бітів "
           "шифротексту всього "
        << parityChanged << " (біти парності не "
           "використовуються).\n";

    if (!csvName.empty()) {
        std::ofstream csv(csvName);

        if (!csv)
            throw std::runtime_error(
                "Не вдалося створити файл " + csvName
            );

        csv << "changed_bits,plaintext,key\n";

        for (int d = 0; d <= 64; ++d)
            csv << d << ',' << hp[d] << ',' << hk[d] << '\n';

        std::cout << "Гістограму записано у " << csvName << '\n';
    }
}

// Блок для показу: символи, що не друкуються, -> '.'.
std::string asciiBlock(Block v) {
    std::string s;

    for (int i = 7; i >= 0; --i) {
        int ch = static_cast<int>((v >> (8 * i)) & 0xFF);

        s += (ch >= 32 && ch < 127) ? static_cast<char>(ch) : '.';
    }

    return s;
}

// Порівнює відкритий текст з тим, що вийшло після
// розшифрування пошкодженого шифротексту.
void printDamage(
    const Bytes& orig,
    const Bytes& got,
    bool showDiff = true
) {
    for (std::size_t i = 0; i < orig.size(); i += 8) {
        Block a = loadBlock(&orig[i]);
        Block b = loadBlock(&got[i]);

        std::cout
            << "  блок " << i / 8 + 1
            << ": " << toHex(b) << "  |" << asciiBlock(b)
            << '|';

        if (showDiff) {
            std::cout
                << "  змінено бітів: " << std::setw(2)
                << popcount64(a ^ b);

            if (a != b)
                std::cout << "  (xor = " << toHex(a ^ b) << ')';
        }

        std::cout << '\n';
    }
}

// Поширення помилки в CBC: інвертуємо один біт шифротексту
// (і окремо IV) та дивимось, які блоки зіпсовано.
void cbcErrorMode() {
    KeySchedule ks = makeSchedule(0x0123456789ABCDEFULL);
    const Block iv = 0x1234567890ABCDEFULL;

    Bytes text = toBytes(
        "Lab 4: DES in CBC mode, error propagation."
    );

    Bytes padded = padPkcs7(text);
    Bytes enc = cbcEncrypt(ks, iv, padded);

    std::cout << "Відкритий текст (з доповненням):\n";
    printDamage(padded, padded, false);

    // 1. Один біт у шифротексті: блок 3 (байт 2, маска 0x10).
    Bytes bad = enc;
    bad[2 * 8 + 2] ^= 0x10;

    std::cout
        << "\n1. Інвертовано біт у блоці шифротексту C3 "
           "(байт 3, маска 10).\n"
           "   P3 повністю зіпсовано, у P4 змінився рівно "
           "той самий біт, решта цілі:\n";

    Bytes dec = cbcDecrypt(ks, iv, bad);
    printDamage(padded, dec);

    // 2. Біт в IV: змінюється лише перший блок, і саме той біт.
    std::cout
        << "\n2. Інвертовано біт у IV (байт 1, маска 01).\n"
           "   Змінюється тільки P1, причому керовано:\n";

    dec = cbcDecrypt(ks, iv ^ (1ULL << 56), enc);
    printDamage(padded, dec);

    // 3. Останній блок: зіпсовано і доповнення.
    bad = enc;
    bad.back() ^= 0x01;

    std::cout
        << "\n3. Інвертовано біт в останньому блоці "
           "шифротексту:\n";

    dec = cbcDecrypt(ks, iv, bad);
    printDamage(padded, dec);

    try {
        unpadPkcs7(dec);
        std::cout
            << "   Доповнення випадково виявилося "
               "коректним.\n";
    } catch (const std::exception& e) {
        std::cout << "   Зняття доповнення: " << e.what() << '\n';
    }
}

// Скільки різних 8-байтових блоків у data[from, from + len).
std::size_t distinctBlocks(
    const Bytes& data,
    std::size_t from,
    std::size_t len
) {
    std::unordered_set<Block> seen;

    for (std::size_t pos = from; pos + 8 <= from + len; pos += 8)
        seen.insert(loadBlock(&data[pos]));

    return seen.size();
}

// ECB проти CBC на зображенні BMP. Заголовок (до
// зміщення bfOffBits) не шифруємо, тому файли
// відкриваються як зображення. Доповнення немає:
// неповний хвіст пікселів залишається як є.
void ecbMode(
    const std::string& inName,
    const std::string& ecbName,
    const std::string& cbcName
) {
    Bytes img = readFile(inName);

    if (img.size() < 54 || img[0] != 'B' || img[1] != 'M')
        throw std::runtime_error("Це не файл BMP.");

    // bfOffBits: байти 10..13, молодший перший.
    std::size_t offset =
        static_cast<std::size_t>(img[10])
        | static_cast<std::size_t>(img[11]) << 8
        | static_cast<std::size_t>(img[12]) << 16
        | static_cast<std::size_t>(img[13]) << 24;

    if (offset >= img.size())
        throw std::runtime_error("Хибний заголовок BMP.");

    KeySchedule ks = makeSchedule(0x133457799BBCDFF1ULL);
    const Block iv = 0x1234567890ABCDEFULL;

    std::size_t len = (img.size() - offset) / 8 * 8;

    Bytes pixels(img.begin() + offset, img.begin() + offset + len);

    // ECB: кожен блок окремо, без зчеплення.
    Bytes ecb = img;

    for (std::size_t pos = 0; pos < len; pos += 8) {
        Block c = desBlock(ks, loadBlock(&pixels[pos]), false);

        storeBlock(c, &ecb[offset + pos]);
    }

    // CBC: блоки зчеплені.
    Bytes body = cbcEncrypt(ks, iv, pixels);
    Bytes cbc = img;

    std::copy(body.begin(), body.end(), cbc.begin() + offset);

    writeFile(ecbName, ecb);
    writeFile(cbcName, cbc);

    std::size_t total = len / 8;

    std::cout
        << "Заголовок BMP: " << offset
        << " байт (не шифрується), пікселі: " << len
        << " байт = " << total << " блоків\n"
        << "Різних блоків у відкритому тексті: "
        << distinctBlocks(img, offset, len)
        << "\nРізних блоків після ECB:          "
        << distinctBlocks(ecb, offset, len)
        << "\nРізних блоків після CBC:          "
        << distinctBlocks(cbc, offset, len)
        << "\nЗаписано: " << ecbName << ", " << cbcName
        << '\n';
}

// Секунди -> зрозумілий запис.
std::string humanTime(double sec) {
    const double day = 86400.0;
    const double year = 365.25 * day;

    std::ostringstream o;
    o << std::fixed << std::setprecision(1);

    if (sec < 120)
        o << sec << " с";
    else if (sec < 7200)
        o << sec / 60 << " хв";
    else if (sec < 2 * day)
        o << sec / 3600 << " год";
    else if (sec < 2 * year)
        o << sec / day << " діб";
    else if (sec < 1e6 * year)
        o << sec / year << " років";
    else
        o << std::scientific << std::setprecision(2)
          << sec / year << " років";

    return o.str();
}

// Оцінка повного перебору 2^56 ключів. Швидкість на цьому
// комп'ютері вимірюємо на власній реалізації: розклад
// ключа + шифрування одного блоку на кожен ключ.
void bruteForceMode() {
    const double space = std::ldexp(1.0, 56);
    const std::uint64_t N = 300000;

    Block sink = 0;

    auto start = std::chrono::steady_clock::now();

    for (std::uint64_t i = 0; i < N; ++i) {
        KeySchedule ks = makeSchedule(i * 0x9E3779B97F4A7C15ULL);

        sink ^= desBlock(ks, 0x0123456789ABCDEFULL, false);
    }

    std::chrono::duration<double> el =
        std::chrono::steady_clock::now() - start;

    double rate = static_cast<double>(N) / el.count();
    unsigned threads = std::thread::hardware_concurrency();

    if (threads == 0)
        threads = 1;

    std::cout
        << "4. Повний перебір 2^56 ключів\n"
        << std::scientific << std::setprecision(2)
        << "   Цей комп'ютер, один потік: " << rate
        << " ключів/с (перевірено " << N
        << " ключів, контрольне значення "
        << toHex(sink) << ")\n"
        << "   2^56 = " << space << " ключів\n\n";

    struct Row {
        std::string name;
        double rate;
    };

    // Для апаратури беремо опубліковані швидкості:
    // EFF DES Cracker (1998), у середньому 88.8e9 ключів/с
    // за 56 год пошуку; COPACOBANA (120 FPGA), повний
    // перебір 12.8 діб.
    Row rows[] = {
        {"цей комп'ютер, 1 потік", rate},
        {"цей комп'ютер, " + std::to_string(threads)
             + " потоків (якщо масштабується ідеально)",
         rate * threads},
        {"EFF DES Cracker, 1998 (~250 тис. USD)", 88.8e9},
        {"COPACOBANA, 120 FPGA (~10 тис. USD)",
         space / (12.8 * 86400.0)},
    };

    for (const Row& r : rows) {
        std::cout
            << "   " << r.name << '\n'
            << std::scientific << std::setprecision(2)
            << "     " << r.rate << " ключів/с: повний перебір "
            << humanTime(space / r.rate) << ", у середньому "
            << humanTime(space / r.rate / 2) << '\n';
    }

    std::cout
        << "\n   Із властивістю доповнення (п. 3) обсяг "
           "перебору удвічі менший: 2^55, тобто час скорочується "
           "вдвічі.\n";
}

// Властивості ключа DES (на ядрі, без перевірок з parseKey).
void keyPropsMode() {
    const Block plain = 0x0123456789ABCDEFULL;
    const Block K = 0x133457799BBCDFF1ULL;

    KeySchedule ks = makeSchedule(K);

    std::cout << "1. Ключі, що відрізняються бітами парності\n";

    // Інвертуємо молодший біт кожного байта.
    Block k2 = K ^ 0x0101010101010101ULL;

    std::cout
        << "   K  = " << toHex(K)
        << "  E(K, P)  = " << toHex(desBlock(ks, plain, false))
        << "\n   K' = " << toHex(k2)
        << "  E(K', P) = "
        << toHex(desBlock(makeSchedule(k2), plain, false))
        << "\n   Біти парності не беруть участі в розкладі "
           "ключа (PC1 їх відкидає), результат однаковий. "
           "Програма в режимах enc/dec/mac/verify такий "
           "ключ відхиляє.\n";

    std::cout << "\n2. Слабкі ключі: E(K, E(K, P)) = P\n";

    for (int i = 0; i < 4; ++i) {
        KeySchedule w = makeSchedule(WEAK_KEYS[i]);
        Block c = desBlock(w, plain, false);
        Block c2 = desBlock(w, c, false);

        std::cout
            << "   K = " << toHex(WEAK_KEYS[i])
            << "  E(P) = " << toHex(c)
            << "  E(E(P)) = " << toHex(c2)
            << (c2 == plain ? "  = P\n" : "  != P\n");
    }

    Block twice =
        desBlock(ks, desBlock(ks, plain, false), false);

    std::cout
        << "   Звичайний ключ " << toHex(K)
        << ": E(E(P)) = " << toHex(twice)
        << (twice == plain ? "  = P\n" : "  != P\n");

    std::cout
        << "\n   Напівслабкі ключі (пари): "
           "E(K2, E(K1, P)) = P\n";

    for (int i = 4; i < 16; i += 2) {
        KeySchedule a = makeSchedule(WEAK_KEYS[i]);
        KeySchedule b = makeSchedule(WEAK_KEYS[i + 1]);

        Block back =
            desBlock(b, desBlock(a, plain, false), false);

        std::cout
            << "   " << toHex(WEAK_KEYS[i]) << " / "
            << toHex(WEAK_KEYS[i + 1])
            << "  -> " << toHex(back)
            << (back == plain ? "  = P\n" : "  != P\n");
    }

    std::cout
        << "\n3. Властивість доповнення: "
           "E(~K, ~P) = ~E(K, P)\n";

    Block c = desBlock(ks, plain, false);
    Block cc = desBlock(makeSchedule(~K), ~plain, false);

    std::cout
        << "   ~E(K, P)   = " << toHex(~c)
        << "\n   E(~K, ~P)  = " << toHex(cc)
        << (cc == ~c ? "  збігається\n" : "  РІЗНІ\n");

    RNG rng(4);
    int same = 0;
    const int N = 1000;

    for (int i = 0; i < N; ++i) {
        Block k = rng(), p = rng();

        Block x = desBlock(makeSchedule(~k), ~p, false);
        Block y = ~desBlock(makeSchedule(k), p, false);

        same += x == y;
    }

    std::cout
        << "   Випадкові (K, P): " << same << " з " << N
        << " збіглися.\n"
           "   Наслідок: маючи пари (P, C) і (~P, C'), "
           "перебір ключів скорочується удвічі: "
           "2^55 замість 2^56.\n";
}

// Підроблене повідомлення за двома парами (m1, t1), (m2, t2):
// pad(m1) || (перший блок m2 xor t1) || решта m2.
// Нападник ключа не знає, йому потрібні лише m1, t1 і m2.
// Для m2 потрібно щонайменше 8 байтів: інакше перший блок
// m2 містив би байти доповнення.
Bytes forgeMessage(
    const Bytes& m1,
    Block t1,
    const Bytes& m2
) {
    if (m2.size() < 8)
        throw std::invalid_argument(
            "Для підробки m2 має бути не коротше 8 байтів."
        );

    Bytes forged = padPkcs7(m1);

    Block first = loadBlock(m2.data()) ^ t1;

    forged.resize(forged.size() + 8);
    storeBlock(first, &forged[forged.size() - 8]);

    forged.insert(forged.end(), m2.begin() + 8, m2.end());

    return forged;
}

using MacFn = std::function<Block(const Bytes&)>;

// Захист 1: довжина повідомлення в першому блоці,
// далі звичайний CBC-MAC.
Block lengthMac(const KeySchedule& ks, const Bytes& data) {
    Bytes m(8);

    storeBlock(static_cast<Block>(data.size()), m.data());
    m.insert(m.end(), data.begin(), data.end());

    return cbcMac(ks, m);
}

// Захист 2 (EMAC): CBC-MAC на ключі k1, потім ще одне
// шифрування результату окремим ключем k2.
Block emac(
    const KeySchedule& k1,
    const KeySchedule& k2,
    const Bytes& data
) {
    return desBlock(k2, cbcMac(k1, data), false);
}

// Повідомлення для друку: байти, що не друкуються, як \xNN.
std::string showBytes(const Bytes& data) {
    std::string s;

    for (unsigned char ch : data) {
        if (ch >= 32 && ch < 127) {
            s += static_cast<char>(ch);
        } else {
            s += "\\x" + toHex(ch, 2);
        }
    }

    return s;
}

// Та сама підробка проти заданої схеми MAC.
void tryForge(
    const std::string& title,
    const MacFn& mac,
    const Bytes& m1,
    const Bytes& m2
) {
    Block t1 = mac(m1);
    Block t2 = mac(m2);
    Block t3 = mac(forgeMessage(m1, t1, m2));

    std::cout
        << '\n' << title
        << "\n  MAC(m3) = " << toHex(t3)
        << "\n  MAC(m2) = " << toHex(t2) << '\n'
        << (t3 == t2
                ? "  Підробка пройшла (схема вразлива).\n"
                : "  Не збіглися: підробка не проходить.\n");
}

// Підробка CBC-MAC. "Секретний" ключ є лише всередині
// функції mac; нападник працює тільки з парами
// (повідомлення, MAC).
void forgeMode() {
    KeySchedule secret = makeSchedule(0x0123456789ABCDEFULL);

    auto mac = [&](const Bytes& m) {
        return cbcMac(secret, m);
    };

    Bytes m1 = toBytes("Pay 10 UAH to Olena");
    Bytes m2 = toBytes("Report: all systems are secure");

    Block t1 = mac(m1);
    Block t2 = mac(m2);

    std::cout
        << "Відомі нападнику пари (ключ невідомий):\n"
        << "  m1 = \"" << showBytes(m1) << "\"\n"
        << "  MAC(m1) = " << toHex(t1) << '\n'
        << "  m2 = \"" << showBytes(m2) << "\"\n"
        << "  MAC(m2) = " << toHex(t2) << '\n';

    Bytes forged = forgeMessage(m1, t1, m2);

    std::cout
        << "\nПідроблене повідомлення m3 = pad(m1) || "
           "(m2[0..8) xor MAC(m1)) || m2[8..):\n"
        << "  m3 = \"" << showBytes(forged) << "\"\n"
        << "  довжина " << forged.size() << " байт\n";

    Block t3 = mac(forged);

    std::cout
        << "\nMAC(m3) = " << toHex(t3)
        << "\nMAC(m2) = " << toHex(t2) << '\n'
        << (t3 == t2
                ? "Збігаються: нападник отримав правильний "
                  "MAC для нового повідомлення, не знаючи "
                  "ключа.\n"
                : "Не збіглися.\n");

    // Та сама підробка проти виправлених схем.
    KeySchedule secret2 = makeSchedule(0x133457799BBCDFF1ULL);

    tryForge(
        "Захист 1: довжина повідомлення в першому блоці",
        [&](const Bytes& m) { return lengthMac(secret, m); },
        m1, m2
    );

    std::cout
        << "  Чому це працює: перший блок m3 тепер містить "
           "довжину m3, а не m2. Ланцюжок CBC з першого "
           "блоку іде іншим шляхом, тому внутрішній стан "
           "після pad(m1) не можна \"зшити\" з ланцюжком m2.\n";

    tryForge(
        "Захист 2: EMAC, MAC = E(K2, CBC-MAC(K1, m))",
        [&](const Bytes& m) { return emac(secret, secret2, m); },
        m1, m2
    );

    std::cout
        << "  Чому це працює: нападник бачить не внутрішній "
           "стан ланцюжка, а його шифрування ключем K2. "
           "Прийом з XOR потребує саме внутрішнього стану "
           "після m1, а відновити його без K2 неможливо.\n"
           "\nРежим mac у програмі залишається звичайним "
           "CBC-MAC (як у завданні), захищені варіанти "
           "показано лише тут.\n";
}

// Режим cbc: шифрування CBC із заданим IV (IV у вихідний
// файл не пишеться). Потрібен для звірки з готовими
// векторами, де IV відомий.
void cbcMode(
    Block key,
    Block iv,
    const std::string& inName
) {
    KeySchedule ks = makeSchedule(key);

    Bytes data = readFile(inName);
    Bytes padded = padPkcs7(data);
    Bytes enc = cbcEncrypt(ks, iv, padded);

    std::cout
        << "Ключ: " << toHex(key) << ", IV: " << toHex(iv)
        << "\nВхід: " << data.size() << " байт, з доповненням "
        << padded.size() << " байт\n";

    printCbcChain(ks, iv, padded, padded.size() / 8);

    std::cout << "Шифротекст:";

    for (std::size_t i = 0; i < enc.size(); i += 8)
        std::cout << ' ' << toHex(loadBlock(&enc[i]));

    std::cout << '\n';
}

void usage() {
    std::cerr
        << "Використання:\n"
           "  run.sh block KEYHEX DATAHEX [dec]\n"
           "  run.sh cbc KEYHEX IVHEX файл\n"
           "  run.sh enc KEYHEX вхідний вихідний\n"
           "  run.sh dec KEYHEX вхідний вихідний\n"
           "  run.sh mac KEYHEX файл\n"
           "  run.sh verify KEYHEX файл TAGHEX\n"
           "  run.sh genkey\n"
           "  run.sh avalanche [N] [файл.csv]\n"
           "  run.sh cbcerr\n"
           "  run.sh keyprops\n"
           "  run.sh forge\n"
           "  run.sh brute\n"
           "  run.sh ecb файл.bmp вихід_ecb.bmp вихід_cbc.bmp\n"
           "  run.sh test\n"
           "  run.sh              (інтерактивний режим)\n";
}

int main(int argc, char* argv[]) {
    try {
        if (argc < 2) {
            interactive();
            return 0;
        }

        std::string mode = argv[1];

        if (mode == "interactive") {
            interactive();

        } else if (mode == "block") {
            if (argc != 4 && argc != 5) {
                usage();
                return 2;
            }

            bool decrypt =
                argc == 5 && std::string(argv[4]) == "dec";

            Block key = blockFromHex(argv[2]);

            // Для режиму block ключ не відхиляємо,
            // лише попереджаємо.
            if (!badParityBytes(key).empty())
                std::cerr << "Увага: порушена парність ключа.\n";

            if (weakKind(key) != 0)
                std::cerr << "Увага: слабкий ключ DES.\n";

            blockMode(key, blockFromHex(argv[3]), decrypt);
        } else if (mode == "enc" || mode == "dec") {
            if (argc != 5) {
                usage();
                return 2;
            }

            KeySchedule ks = makeSchedule(parseKey(argv[2]));

            if (mode == "enc")
                encryptFile(ks, argv[3], argv[4]);
            else
                decryptFile(ks, argv[3], argv[4]);

        } else if (mode == "cbc") {
            if (argc != 5) {
                usage();
                return 2;
            }

            Block key = blockFromHex(argv[2]);

            if (!badParityBytes(key).empty())
                std::cerr << "Увага: порушена парність ключа.\n";

            if (weakKind(key) != 0)
                std::cerr << "Увага: слабкий ключ DES.\n";

            cbcMode(key, blockFromHex(argv[3]), argv[4]);

        } else if (mode == "mac") {
            if (argc != 4) {
                usage();
                return 2;
            }

            KeySchedule ks = makeSchedule(parseKey(argv[2]));
            Bytes data = readFile(argv[3]);

            std::cout << toHex(cbcMac(ks, data)) << '\n';

        } else if (mode == "verify") {
            if (argc != 5) {
                usage();
                return 2;
            }

            KeySchedule ks = makeSchedule(parseKey(argv[2]));
            Bytes data = readFile(argv[3]);

            bool ok = cbcMac(ks, data) == blockFromHex(argv[4]);

            std::cout << (ok ? "OK" : "FAIL") << '\n';

            return ok ? 0 : 1;

        } else if (mode == "genkey") {
            std::cout << toHex(randomKey()) << '\n';

        } else if (mode == "avalanche") {
            int trials = argc > 2 ? std::stoi(argv[2]) : 1000;
            std::string csv = argc > 3 ? argv[3] : "";

            if (trials < 1 || argc > 4) {
                usage();
                return 2;
            }

            avalancheMode(trials, csv);

        } else if (mode == "ecb") {
            if (argc != 5) {
                usage();
                return 2;
            }

            ecbMode(argv[2], argv[3], argv[4]);

        } else if (mode == "forge") {
            forgeMode();

        } else if (mode == "brute") {
            bruteForceMode();

        } else if (mode == "keyprops") {
            keyPropsMode();

        } else if (mode == "cbcerr") {
            cbcErrorMode();

        } else if (mode == "test") {
            return selfTest() ? 0 : 1;

        } else {
            usage();
            return 2;
        }

    } catch (const std::exception& e) {
        std::cerr << "Помилка: " << e.what() << '\n';
        return 2;
    }

    return 0;
}
