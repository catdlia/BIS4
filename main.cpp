#include <iostream>
#include <vector>
#include <string>
#include <string_view>
#include <algorithm>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <utility>

bool isValidNumber(std::string_view s) {
    return !s.empty() && std::all_of(s.begin(), s.end(), [](char c) {
        return c >= '0' && c <= '9';
    });
}

struct BigInt {
    std::vector<std::uint8_t> d{0}; // Молодший розряд перший.

    BigInt() = default;

    BigInt(std::uint64_t v) : d{} {
        do {
            d.push_back(static_cast<std::uint8_t>(v % 10));
            v /= 10;
        } while (v != 0);
    }

    explicit BigInt(std::string_view s) : d{} {
        if (!isValidNumber(s))
            throw std::invalid_argument(
                "Очікується невід'ємне ціле число."
            );

        for (auto it = s.rbegin(); it != s.rend(); ++it)
            d.push_back(static_cast<std::uint8_t>(*it - '0'));

        trim();
    }

    void trim() {
        while (d.size() > 1 && d.back() == 0)
            d.pop_back();

        if (d.empty())
            d.push_back(0);
    }

    bool isZero() const {
        return d.size() == 1 && d[0] == 0;
    }

    bool isOdd() const {
        return d[0] % 2 != 0;
    }

    int compare(const BigInt& b) const {
        if (d.size() != b.d.size())
            return d.size() < b.d.size() ? -1 : 1;

        for (std::size_t i = d.size(); i-- > 0;) {
            if (d[i] != b.d[i])
                return d[i] < b.d[i] ? -1 : 1;
        }

        return 0;
    }

    bool operator==(const BigInt& b) const {
        return d == b.d;
    }

    bool operator!=(const BigInt& b) const {
        return !(*this == b);
    }

    bool operator<(const BigInt& b) const {
        return compare(b) < 0;
    }

    bool operator>=(const BigInt& b) const {
        return compare(b) >= 0;
    }

    BigInt operator+(const BigInt& b) const {
        BigInt r;
        r.d.clear();
        int carry = 0;

        for (std::size_t i = 0;
             i < std::max(d.size(), b.d.size()) || carry;
             ++i) {
            int cur = carry;

            if (i < d.size())
                cur += d[i];

            if (i < b.d.size())
                cur += b.d[i];

            r.d.push_back(static_cast<std::uint8_t>(cur % 10));
            carry = cur / 10;
        }

        r.trim();
        return r;
    }

    BigInt operator-(const BigInt& b) const {
        if (*this < b)
            throw std::invalid_argument(
                "Від'ємний результат BigInt."
            );

        BigInt r;
        r.d.clear();
        int borrow = 0;

        for (std::size_t i = 0; i < d.size(); ++i) {
            int cur = d[i] - borrow
                      - (i < b.d.size() ? b.d[i] : 0);

            borrow = cur < 0;

            if (borrow)
                cur += 10;

            r.d.push_back(static_cast<std::uint8_t>(cur));
        }

        r.trim();
        return r;
    }

    BigInt operator*(const BigInt& b) const {
        BigInt r;
        r.d.assign(d.size() + b.d.size(), 0);

        for (std::size_t i = 0; i < d.size(); ++i) {
            int carry = 0;

            for (std::size_t j = 0;
                 j < b.d.size() || carry;
                 ++j) {
                int cur = r.d[i + j] + carry;

                if (j < b.d.size())
                    cur += d[i] * b.d[j];

                r.d[i + j] =
                    static_cast<std::uint8_t>(cur % 10);

                carry = cur / 10;
            }
        }

        r.trim();
        return r;
    }

    BigInt square() const {
        return (*this) * (*this);
    }

    std::pair<BigInt, BigInt> divmod(const BigInt& b) const {
        if (b.isZero())
            throw std::invalid_argument("Ділення на нуль.");

        BigInt q, r;
        q.d.assign(d.size(), 0);

        for (std::size_t i = d.size(); i-- > 0;) {
            if (!r.isZero())
                r.d.insert(r.d.begin(), 0);

            r.d[0] = d[i];
            r.trim();

            while (r >= b) {
                r = r - b;
                ++q.d[i];
            }
        }

        q.trim();
        return {q, r};
    }

    BigInt operator/(const BigInt& b) const {
        return divmod(b).first;
    }

    BigInt operator%(const BigInt& b) const {
        return divmod(b).second;
    }

    BigInt div2() const {
        BigInt r = *this;
        int carry = 0;

        for (std::size_t i = r.d.size(); i-- > 0;) {
            int cur = carry * 10 + r.d[i];

            r.d[i] =
                static_cast<std::uint8_t>(cur / 2);

            carry = cur % 2;
        }

        r.trim();
        return r;
    }

    unsigned modSmall(unsigned m) const {
        if (m == 0)
            throw std::invalid_argument("Ділення на нуль.");

        std::uint64_t r = 0;

        for (std::size_t i = d.size(); i-- > 0;)
            r = (r * 10 + d[i]) % m;

        return static_cast<unsigned>(r);
    }

    std::string toString() const {
        std::string s;

        for (auto it = d.rbegin(); it != d.rend(); ++it)
            s += static_cast<char>('0' + *it);

        return s;
    }
};

BigInt modPow(
    BigInt base,
    BigInt exp,
    const BigInt& mod,
    bool verbose = false
) {
    if (mod.isZero())
        throw std::invalid_argument(
            "Модуль має бути більшим за 0."
        );

    BigInt result = BigInt(1) % mod;
    base = base % mod;
    std::size_t step = 1;

    while (!exp.isZero()) {
        if (verbose) {
            std::cout
                << "Крок " << step++
                << ": exp=" << exp.toString()
                << ", res=" << result.toString()
                << ", base=" << base.toString()
                << '\n';
        }

        if (exp.isOdd())
            result = (result * base) % mod;

        exp = exp.div2();

        if (!exp.isZero())
            base = base.square() % mod;
    }

    return result;
}

BigInt gcd(BigInt a, BigInt b) {
    while (!b.isZero()) {
        BigInt r = a % b;
        a = b;
        b = r;
    }

    return a;
}

// Розширений алгоритм Евкліда.
// Коефіцієнти зберігаються за модулем m,
// тому від'ємні BigInt не потрібні.
BigInt modInverse(const BigInt& a, const BigInt& m) {
    if (m < BigInt(2))
        throw std::invalid_argument(
            "Модуль обернення має бути >= 2."
        );

    BigInt r = m;
    BigInt nextR = a % m;
    BigInt t(0), nextT(1);

    while (!nextR.isZero()) {
        auto [q, remainder] = r.divmod(nextR);

        BigInt product = (q * nextT) % m;

        BigInt newT = t >= product
            ? t - product
            : m - (product - t);

        r = nextR;
        nextR = remainder;

        t = nextT;
        nextT = newT;
    }

    if (r != BigInt(1))
        throw std::invalid_argument(
            "Оберненого елемента не існує."
        );

    return t;
}

using RNG = std::mt19937_64;
constexpr int ROUNDS = 32;

// Рівномірний вибір числа з [0, limit-1]
// методом відкидання.
BigInt randomBelow(const BigInt& limit, RNG& rng) {
    if (limit.isZero())
        throw std::invalid_argument("Порожній діапазон.");

    std::uniform_int_distribution<int> digit(0, 9);

    while (true) {
        std::string s(limit.d.size(), '0');

        for (char& c : s)
            c = static_cast<char>('0' + digit(rng));

        BigInt x(s);

        if (x < limit)
            return x;
    }
}

BigInt randomBase(const BigInt& n, RNG& rng) {
    // Основи від 2 до n-2 включно.
    return randomBelow(n - BigInt(3), rng) + BigInt(2);
}

bool fermatTest(
    const BigInt& n,
    int rounds,
    RNG& rng,
    bool verbose = false
) {
    if (rounds < 1)
        throw std::invalid_argument(
            "Потрібен хоча б один раунд."
        );

    if (n == BigInt(2) || n == BigInt(3))
        return true;

    if (n < BigInt(2) || !n.isOdd())
        return false;

    BigInt exp = n - BigInt(1);

    for (int i = 0; i < rounds; ++i) {
        BigInt a = randomBase(n, rng);
        BigInt r = modPow(a, exp, n);

        if (verbose) {
            std::cout
                << "Ферма " << i + 1
                << ": a=" << a.toString()
                << ", a^(n-1) mod n="
                << r.toString() << '\n';
        }

        if (r != BigInt(1))
            return false;
    }

    return true;
}

// Передумови одного раунду:
// n >= 5 непарне, 2 <= a <= n-2.
bool millerRabinRound(
    const BigInt& n,
    const BigInt& a,
    bool verbose = false
) {
    BigInt nm1 = n - BigInt(1);
    BigInt oddPart = nm1;
    unsigned s = 0;

    while (!oddPart.isOdd()) {
        oddPart = oddPart.div2();
        ++s;
    }

    BigInt x = modPow(a, oddPart, n);

    if (verbose) {
        std::cout
            << "n-1 = 2^" << s
            << " * " << oddPart.toString()
            << "; a=" << a.toString()
            << "; x0=" << x.toString()
            << '\n';
    }

    if (x == BigInt(1) || x == nm1)
        return true;

    for (unsigned r = 1; r < s; ++r) {
        x = x.square() % n;

        if (verbose) {
            std::cout
                << "x" << r << '='
                << x.toString() << '\n';
        }

        if (x == nm1)
            return true;

        if (x == BigInt(1))
            return false;
    }

    return false;
}

bool millerRabinTest(
    const BigInt& n,
    int rounds,
    RNG& rng
) {
    if (rounds < 1)
        throw std::invalid_argument(
            "Потрібен хоча б один раунд."
        );

    if (n == BigInt(2) || n == BigInt(3))
        return true;

    if (n < BigInt(2) || !n.isOdd())
        return false;

    for (int i = 0; i < rounds; ++i) {
        if (!millerRabinRound(n, randomBase(n, rng)))
            return false;
    }

    return true;
}

bool isProbablePrime(const BigInt& n, RNG& rng) {
    if (n < BigInt(2))
        return false;

    for (unsigned p : {
        2u, 3u, 5u, 7u, 11u, 13u, 17u, 19u,
        23u, 29u, 31u, 37u, 41u, 43u, 47u,
        53u, 59u, 61u, 67u, 71u, 73u, 79u,
        83u, 89u, 97u
    }) {
        if (n == BigInt(p))
            break;

        if (n.modSmall(p) == 0)
            return false;
    }

    return fermatTest(n, ROUNDS, rng)
        && millerRabinTest(n, ROUNDS, rng);
}

BigInt generatePrime(int digits, RNG& rng) {
    if (digits < 2 || digits > 50)
        throw std::invalid_argument(
            "Кількість цифр має бути від 2 до 50."
        );

    std::uniform_int_distribution<int> first(1, 9);
    std::uniform_int_distribution<int> middle(0, 9);
    std::uniform_int_distribution<int> last(0, 3);

    const char endings[] = {'1', '3', '7', '9'};

    for (std::uint64_t attempt = 1; ; ++attempt) {
        std::string s(
            static_cast<std::size_t>(digits), '0'
        );

        s.front() =
            static_cast<char>('0' + first(rng));

        for (int i = 1; i < digits - 1; ++i) {
            s[static_cast<std::size_t>(i)] =
                static_cast<char>('0' + middle(rng));
        }

        s.back() = endings[last(rng)];

        BigInt candidate(s);
        bool ok = isProbablePrime(candidate, rng);

        std::cout
            << "Кандидат " << attempt
            << ": " << s
            << (ok
                ? " -> прийнято\n"
                : " -> відхилено\n");

        if (ok) {
            std::cout
                << "Пройдено Ферма: " << ROUNDS
                << " раунди; Міллера-Рабіна: "
                << ROUNDS << " раунди.\n";

            return candidate;
        }
    }
}

struct RSAKey {
    BigInt p, q, n, phi, e, d;
};

// p і q повинні бути різними простими числами,
// більшими за 2.
RSAKey makeRSA(
    const BigInt& p,
    const BigInt& q,
    BigInt e = BigInt(65537)
) {
    if (p == q || p < BigInt(3) || q < BigInt(3)) {
        throw std::invalid_argument(
            "Потрібні різні прості p і q > 2."
        );
    }

    BigInt n = p * q;

    BigInt phi =
        (p - BigInt(1)) * (q - BigInt(1));

    if (e < BigInt(2)
        || e >= phi
        || gcd(e, phi) != BigInt(1)) {
        e = BigInt(3);

        while (e < phi && gcd(e, phi) != BigInt(1))
            e = e + BigInt(2);
    }

    if (e >= phi)
        throw std::runtime_error(
            "Не вдалося обрати e."
        );

    BigInt d = modInverse(e, phi);

    return {p, q, n, phi, e, d};
}

void printRSA(const RSAKey& k) {
    std::cout
        << "p = " << k.p.toString()
        << "\nq = " << k.q.toString()
        << "\nn = " << k.n.toString()
        << "\nphi = " << k.phi.toString()
        << "\ne = " << k.e.toString()
        << "\nd = " << k.d.toString()
        << "\ngcd(e, phi) = "
        << gcd(k.e, k.phi).toString()
        << "\n(e*d) mod phi = "
        << ((k.e * k.d) % k.phi).toString()
        << '\n';
}

void rsaDemo(
    const RSAKey& k,
    const BigInt& message
) {
    if (message >= k.n)
        throw std::invalid_argument(
            "Повідомлення має бути < n."
        );

    BigInt c = modPow(message, k.e, k.n);
    BigInt restored = modPow(c, k.d, k.n);

    std::cout
        << "m = " << message.toString()
        << "\nc = " << c.toString()
        << "\nm' = " << restored.toString()
        << "\nПеревірка RSA: "
        << (restored == message ? "OK" : "ПОМИЛКА")
        << '\n';
}

void controlExamples() {
    for (std::uint64_t value : {
        97ULL, 91ULL, 561ULL
    }) {
        BigInt n(value);
        BigInt a(2);

        std::cout
            << "\nn = " << n.toString()
            << "; Ферма, a=2: "
            << modPow(
                a, n - BigInt(1), n
            ).toString()
            << '\n';

        bool ok = millerRabinRound(n, a, true);

        std::cout
            << "Раунд Міллера-Рабіна: "
            << (ok ? "пройдено" : "складене")
            << '\n';
    }

    std::cout << "\nКонтрольний приклад RSA\n";

    RSAKey key = makeRSA(
        BigInt(61), BigInt(53), BigInt(17)
    );

    printRSA(key);
    rsaDemo(key, BigInt(65));
}

std::string readNumber(const std::string& prompt) {
    while (true) {
        std::cout << prompt;

        std::string s;

        if (!(std::cin >> s))
            throw std::runtime_error(
                "Введення завершено."
            );

        if (isValidNumber(s))
            return s;

        std::cout
            << "Помилка: введіть невід'ємне "
               "ціле число цифрами.\n";
    }
}

int readInt(
    const std::string& prompt,
    int minValue,
    int maxValue
) {
    while (true) {
        BigInt value(readNumber(prompt));

        if (value >= BigInt(
                static_cast<std::uint64_t>(minValue)
            )
            && value < BigInt(
                static_cast<std::uint64_t>(maxValue + 1)
            )) {
            return std::stoi(value.toString());
        }

        std::cout
            << "Допустимий діапазон: "
            << minValue << ".." << maxValue
            << '\n';
    }
}

int main() {
    try {
        std::random_device rd;

        std::seed_seq seed{
            rd(), rd(), rd(), rd(),
            rd(), rd(), rd(), rd()
        };

        // Навчальний PRNG, не криптографічний генератор.
        RNG rng(seed);

        while (true) {
            std::cout
                << "\n1. БДП з лабораторної 1\n"
                   "2. Перевірка числа\n"
                   "3. Генерація простого числа\n"
                   "4. Генерація ключів RSA\n"
                   "5. Контрольні приклади\n"
                   "0. Вихід\n";

            int choice = readInt(
                "Оберіть дію: ", 0, 5
            );

            if (choice == 0)
                break;

            try {
                if (choice == 1) {
                    BigInt a(readNumber("База: "));
                    BigInt exp(readNumber("Показник: "));

                    BigInt mod(
                        readNumber("Модуль (> 0): ")
                    );

                    BigInt result =
                        modPow(a, exp, mod, true);

                    std::cout
                        << "Результат: "
                        << result.toString()
                        << '\n';

                } else if (choice == 2) {
                    BigInt n(
                        readNumber("Число n: ")
                    );

                    bool f = fermatTest(
                        n, ROUNDS, rng, true
                    );

                    bool mr = millerRabinTest(
                        n, ROUNDS, rng
                    );

                    std::cout
                        << "Тест Ферма: "
                        << (f
                            ? "пройдено"
                            : "не пройдено")
                        << "\nТест Міллера-Рабіна: "
                        << (mr
                            ? "пройдено"
                            : "не пройдено")
                        << "\nВисновок: "
                        << (f && mr
                            ? "ймовірно просте"
                            : "не є простим")
                        << '\n';

                } else if (choice == 3) {
                    int digits = readInt(
                        "Кількість цифр (2..50): ",
                        2, 50
                    );

                    BigInt p =
                        generatePrime(digits, rng);

                    std::cout
                        << "Ймовірно просте p = "
                        << p.toString()
                        << '\n';

                } else if (choice == 4) {
                    int digits = readInt(
                        "Кількість цифр КОЖНОГО "
                        "з p і q (2..50): ",
                        2, 50
                    );

                    std::cout << "Генерація p\n";

                    BigInt p =
                        generatePrime(digits, rng);

                    BigInt q;

                    do {
                        std::cout << "Генерація q\n";
                        q = generatePrime(digits, rng);
                    } while (q == p);

                    RSAKey key = makeRSA(p, q);
                    printRSA(key);

                    std::cout
                        << "Відкритий ключ: (n, e); "
                           "закритий ключ: (n, d).\n";

                    BigInt message;

                    do {
                        message = BigInt(
                            readNumber(
                                "Повідомлення m "
                                "(0 <= m < n): "
                            )
                        );

                        if (message >= key.n) {
                            std::cout
                                << "Помилка: m має бути "
                                   "меншим за n.\n";
                        }
                    } while (message >= key.n);

                    rsaDemo(key, message);

                } else {
                    controlExamples();
                }

            } catch (const std::exception& e) {
                if (!std::cin)
                    return 0;

                std::cout
                    << "Помилка: "
                    << e.what()
                    << '\n';
            }
        }

    } catch (const std::exception& e) {
        std::cerr
            << "Завершення: "
            << e.what()
            << '\n';

        return 1;
    }

    return 0;
}