// Prints test vectors for the Rattle port, computed by the C++ library.
//
// Each line is an operation and its numbers in hexadecimal, without signs:
//
//   add A B SUM
//   sub A B DIFFERENCE      (A >= B)
//   mul A B PRODUCT
//   sqr A SQUARE
//   div A B QUOTIENT REMAINDER   (B > 0)
//
// and with signs, where a negative number has `-` before it:
//
//   sadd A B SUM
//   ssub A B DIFFERENCE
//   smul A B PRODUCT
//   sdiv A B QUOTIENT REMAINDER   (B != 0, the quotient rounded toward zero)
//   cmp A B ORDER                 (-1, 0 or 1)
//   shl A COUNT RESULT            (COUNT in decimal; the magnitude times 2^COUNT)
//   shr A COUNT RESULT            (the magnitude divided by 2^COUNT, rounded down)
//   pow A EXPONENT RESULT         (EXPONENT in decimal)
//   dec A TEXT                    (TEXT is A in decimal)
//   divx A B QUOTIENT             (B divides A)
//   f64 BITS RESULT               (BITS are those of a floating-point number, RESULT its whole part)
//   f80 TOP MANTISSA RESULT       (the same for an x87 80-bit number: its top 16 bits, and the 64 below)
//   f128 BITS RESULT              (the same for an IEEE 128-bit number; RESULT is `none` without a whole part)
//
// and number theory, where counts and small arguments are in decimal:
//
//   powmod BASE EXPONENT MODULUS RESULT
//   gcd A B GCD
//   xgcd A B GCD X Y              (A * X + B * Y = GCD)
//   prime N 0|1
//   nextprime N PRIME
//   sqrt N ROOT REST
//   root N DEGREE ROOT REST
//   fact N RESULT
//   binom N K RESULT
//   crt MODULI VALUE RESIDUES RESULT   (lists with commas; RESIDUES are those of VALUE)
//   crtx MODULI RESIDUES RESULT        (any residues, some above their moduli)
//   ratrec RESIDUE MODULUS NBOUND DBOUND NUMERATOR DENOMINATOR   (or `none` for the last two)
//
// and decimals, each a whole number U and a scale S in decimal, and expressions:
//
//   dstr U S TEXT                 (TEXT is the number written out)
//   dparse TEXT U S
//   dadd U1 S1 U2 S2 U S          (and dsub, dmul)
//   ddiv U1 S1 U2 S2 SCALE MODE U (MODE from 0: up, down, ceiling, floor, half up, half down, half even)
//   dscale U S SCALE MODE U
//   dstrip U S U S
//   dcmp U1 S1 U2 S2 ORDER
//   eval RESULT EXPRESSION        (RESULT is `error` where there is no value)
//
// The first argument names a group of operations and the second the largest length in limbs. The numbers
// come from a fixed seed, so two runs print the same text. Lengths follow the library's dispatch
// thresholds, so that each algorithm computes some of the lines.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <initializer_list>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "biginteger/BigInteger.h"
#include "biginteger/common/Builder.h"
#include "biginteger/ops/Operations.h"
#include "bigdecimal/BigDecimal.h"
#include "biginteger/calculator/ExpressionEvaluator.h"

using BigMath::BigInteger;
using BigMath::DataT;

namespace
{
    // SplitMix64, which needs no library and gives the same numbers everywhere.
    struct Random
    {
        std::uint64_t state;

        std::uint64_t Next()
        {
            std::uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
            z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
            z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
            return z ^ (z >> 31);
        }

        std::uint64_t Below(std::uint64_t bound) { return Next() % bound; }
    };

    // A number of `limbs` limbs. Runs of all-ones and all-zero limbs make long carries and borrows.
    BigInteger Number(Random &random, std::size_t limbs)
    {
        std::vector<DataT> data(limbs);
        const std::uint64_t shape = random.Below(8);
        for (std::size_t i = 0; i < limbs; ++i)
        {
            if (shape == 0)
                data[i] = ~DataT{0};
            else if (shape == 1)
                data[i] = random.Below(4) == 0 ? random.Next() : ~DataT{0};
            else if (shape == 2)
                data[i] = random.Below(4) == 0 ? random.Next() : 0;
            else
                data[i] = random.Next();
        }
        if (limbs > 0 && data[limbs - 1] == 0)
            data[limbs - 1] = 1;
        return BigInteger(std::move(data), false);
    }

    std::string Hex(BigInteger const &number)
    {
        const auto limbs = number.Limbs();
        std::size_t top = limbs.size();
        while (top > 0 && limbs[top - 1] == 0)
            --top;
        if (top == 0)
            return "0";
        char buffer[17];
        std::snprintf(buffer, sizeof buffer, "%llx", static_cast<unsigned long long>(limbs[top - 1]));
        std::string text = buffer;
        for (std::size_t i = top - 1; i-- > 0;)
        {
            std::snprintf(buffer, sizeof buffer, "%016llx", static_cast<unsigned long long>(limbs[i]));
            text += buffer;
        }
        return text;
    }

    void Core(Random &random, std::size_t la, std::size_t lb)
    {
        const BigInteger a = Number(random, la);
        const BigInteger b = Number(random, lb);
        const std::string ha = Hex(a), hb = Hex(b);

        std::printf("add %s %s %s\n", ha.c_str(), hb.c_str(), Hex(BigMath::Add(a, b)).c_str());

        const bool ordered = a.CompareTo(b) >= 0;
        const BigInteger &high = ordered ? a : b;
        const BigInteger &low = ordered ? b : a;
        std::printf("sub %s %s %s\n", Hex(high).c_str(), Hex(low).c_str(), Hex(BigMath::Subtract(high, low)).c_str());

        std::printf("mul %s %s %s\n", ha.c_str(), hb.c_str(), Hex(BigMath::Multiply(a, b)).c_str());
        std::printf("sqr %s %s\n", ha.c_str(), Hex(BigMath::Multiply(a, a)).c_str());

        if (lb > 0)
        {
            const auto [quotient, remainder] = BigMath::DivideAndRemainder(a, b);
            std::printf("div %s %s %s %s\n", ha.c_str(), hb.c_str(), Hex(quotient).c_str(), Hex(remainder).c_str());
        }
    }

    // The magnitudes: sums, differences, products, squares and quotients.
    void CoreGroup(Random &random, std::size_t most)
    {
        // Every pair of small lengths, where the edge cases are.
        for (std::size_t la = 0; la <= 6; ++la)
            for (std::size_t lb = 0; lb <= 6; ++lb)
                for (int repeat = 0; repeat < 4; ++repeat)
                    Core(random, la, lb);

        // Lengths on each side of the thresholds, in the shapes that choose among the algorithms.
        const std::size_t edges[] = {7, 8, 15, 16, 17, 23, 24, 25, 31, 32, 33, 39, 40, 41, 47, 48, 49, 63, 64,
                                     65, 95, 96, 97, 127, 128, 129, 159, 160, 161, 167, 168, 169, 191, 192,
                                     193, 255, 256, 257, 335, 336, 337, 400, 503, 504, 505, 640, 768, 1024,
                                     1399, 1400, 1401, 1536, 2048, 2800, 3072, 4096, 6000};
        for (std::size_t la : edges)
        {
            if (la > most)
                break;
            const std::size_t shorter[] = {la, la - 1, la / 2 + 1, la / 2, 2 * la / 3 + 1, 2 * la / 3, la / 3,
                                           la / 4, 1, 2, 3, 24, 25};
            for (std::size_t lb : shorter)
                if (lb <= la)
                    Core(random, la, lb);
            Core(random, la + 1, la);
            if (la <= 2048)
            {
                Core(random, 2 * la - 1, la);
                Core(random, 2 * la, la);
                Core(random, 2 * la + 1, la);
                Core(random, 3 * la, la);
            }
            if (la <= 512)
                Core(random, 7 * la + 3, la);
        }
    }

    std::string Text(BigInteger const &number)
    {
        const std::string text = Hex(number);
        return number.IsNegative() && text != "0" ? "-" + text : text;
    }

    BigInteger Signed(Random &random, std::size_t limbs)
    {
        const BigInteger magnitude = Number(random, limbs);
        const auto data = magnitude.Limbs();
        return BigInteger(std::vector<DataT>(data.begin(), data.end()), limbs > 0 && random.Below(2) == 1);
    }

    BigInteger Small(DataT value) { return BigInteger(std::vector<DataT>{value}, false); }

    // One number in both wider formats: the top 16 bits, and the 64 digits from the leading 1 on.
    void Wide(unsigned top, std::uint64_t mantissa, const std::string &whole)
    {
        std::printf("f80 %x %llx %s\n", top, static_cast<unsigned long long>(mantissa), whole.c_str());
        std::printf("f128 %llx%016llx %s\n",
                    static_cast<unsigned long long>(std::uint64_t(top) << 48 | mantissa << 1 >> 16),
                    static_cast<unsigned long long>(mantissa << 49), whole.c_str());
    }

    BigInteger PowerOfTwo(std::size_t exponent)
    {
        std::vector<DataT> data(exponent / 64 + 1, 0);
        data.back() = DataT{1} << (exponent % 64);
        return BigInteger(std::move(data), false);
    }

    void SignedPair(Random &random, std::size_t la, std::size_t lb)
    {
        const BigInteger a = Signed(random, la);
        const BigInteger b = Signed(random, lb);
        const std::string ta = Text(a), tb = Text(b);
        std::printf("sadd %s %s %s\n", ta.c_str(), tb.c_str(), Text(BigMath::Add(a, b)).c_str());
        std::printf("ssub %s %s %s\n", ta.c_str(), tb.c_str(), Text(BigMath::Subtract(a, b)).c_str());
        std::printf("smul %s %s %s\n", ta.c_str(), tb.c_str(), Text(BigMath::Multiply(a, b)).c_str());
        if (lb > 0)
        {
            const auto [quotient, remainder] = BigMath::DivideAndRemainder(a, b);
            std::printf("sdiv %s %s %s %s\n", ta.c_str(), tb.c_str(), Text(quotient).c_str(), Text(remainder).c_str());
        }
        const int order = a.CompareTo(b);
        std::printf("cmp %s %s %d\n", ta.c_str(), tb.c_str(), order < 0 ? -1 : order > 0 ? 1 : 0);
        std::printf("cmp %s %s 0\n", ta.c_str(), ta.c_str());
    }

    // Sums and differences of two magnitudes of the same length, see SignedGroup.
    void EqualLength(Random &random, std::size_t n)
    {
        const DataT all = ~DataT(0);
        std::vector<DataT> ones(n, all), unit(n, 0), top(n, 0), topUnit(n, 0), random_limbs(n);
        unit[0] = 1;
        top[n - 1] = DataT(1) << 63;
        topUnit = top;
        topUnit[0] = 1;
        for (DataT &limb : random_limbs)
            limb = random.Next();
        const std::vector<DataT> pairs[][2] = {{ones, ones}, {ones, unit}, {top, topUnit}, {random_limbs, random_limbs}};
        for (auto const &pair : pairs)
            for (int signs = 0; signs < 4; ++signs)
            {
                const BigInteger a(pair[0], (signs & 1) != 0);
                const BigInteger b(pair[1], (signs & 2) != 0);
                const std::string ta = Text(a), tb = Text(b);
                std::printf("sadd %s %s %s\n", ta.c_str(), tb.c_str(), Text(BigMath::Add(a, b)).c_str());
                std::printf("ssub %s %s %s\n", ta.c_str(), tb.c_str(), Text(BigMath::Subtract(a, b)).c_str());
                const int order = a.CompareTo(b);
                std::printf("cmp %s %s %d\n", ta.c_str(), tb.c_str(), order < 0 ? -1 : order > 0 ? 1 : 0);
            }
        // A difference that cancels to zero, and one with equal magnitudes and opposite signs.
        const BigInteger x(random_limbs, false);
        std::printf("ssub %s %s 0\n", Text(x).c_str(), Text(x).c_str());
        std::printf("sadd %s %s 0\n", Text(x).c_str(), Text(BigMath::Subtract(Small(0), x)).c_str());
    }

    void Shifts(Random &random, std::size_t la)
    {
        const BigInteger a = Signed(random, la);
        const std::size_t counts[] = {0, 1, 7, 63, 64, 65, 127, 128, 200, random.Below(64 * la + 70)};
        for (std::size_t count : counts)
        {
            const BigInteger power = PowerOfTwo(count);
            std::printf("shl %s %zu %s\n", Text(a).c_str(), count, Text(BigMath::Multiply(a, power)).c_str());
            std::printf("shr %s %zu %s\n", Text(a).c_str(), count, Text(BigMath::Divide(a, power)).c_str());
        }
    }

    void Powers(Random &random, std::size_t la)
    {
        const BigInteger a = Signed(random, la);
        const unsigned exponents[] = {0, 1, 2, 3, 5, 10, 17, 64, 100};
        BigInteger power = Small(1);
        unsigned reached = 0;
        for (unsigned exponent : exponents)
        {
            for (; reached < exponent; ++reached)
                power = BigMath::Multiply(power, a);
            std::printf("pow %s %u %s\n", Text(a).c_str(), exponent, Text(power).c_str());
        }
    }

    void Decimal(BigInteger const &a)
    {
        std::printf("dec %s %s\n", Text(a).c_str(), BigMath::ToString(a).c_str());
    }

    // Numbers with signs: arithmetic, comparison, shifts, powers and decimal text.
    void SignedGroup(Random &random, std::size_t most)
    {
        for (std::size_t la = 0; la <= 5; ++la)
            for (std::size_t lb = 0; lb <= 5; ++lb)
                for (int repeat = 0; repeat < 6; ++repeat)
                    SignedPair(random, la, lb);
        const std::size_t pairs[][2] = {{10, 3}, {3, 10}, {40, 40}, {100, 37}, {300, 300}, {700, 200},
                                        {200, 700}, {2000, 1000}, {4000, 1600}, {6000, 6000}};
        for (auto const &pair : pairs)
            if (pair[0] <= most && pair[1] <= most)
                for (int repeat = 0; repeat < 4; ++repeat)
                    SignedPair(random, pair[0], pair[1]);

        for (std::size_t la = 0; la <= 6; ++la)
            for (int repeat = 0; repeat < 3; ++repeat)
                Shifts(random, la);
        Shifts(random, 100);

        for (std::size_t la = 0; la <= 3; ++la)
            for (int repeat = 0; repeat < 3; ++repeat)
                Powers(random, la);

        // Lengths on each side of where the text is split in two, and where it is split again.
        for (std::size_t la = 0; la <= 70; ++la)
            for (int repeat = 0; repeat < 3; ++repeat)
                Decimal(Signed(random, la));
        // Limb counts on each side of the decimal writer's leaf, which holds 22 limbs.
        for (std::size_t la : {21, 22, 23})
            if (la <= most)
                for (int repeat = 0; repeat < 2; ++repeat)
                    Decimal(Signed(random, la));
        const std::size_t lengths[] = {100, 127, 128, 129, 200, 333, 500, 1000, 2000, 3000, 5000, 8000};
        for (std::size_t la : lengths)
            if (la <= most)
                for (int repeat = 0; repeat < 2; ++repeat)
                    Decimal(Signed(random, la));

        // Equal lengths, where a carry runs through every limb, a borrow runs through zeros and a
        // difference shrinks from n limbs to one, each with every pair of signs.
        for (std::size_t n : {4, 5, 15, 16, 17, 64, 1024})
            if (n <= most)
                EqualLength(random, n);

        // Exact quotients: every small shape, long ones, and divisors that end in zero bits and limbs.
        const std::size_t exact[][2] = {{10, 100}, {100, 10}, {47, 47}, {48, 48}, {60, 60}, {200, 50}, {50, 200},
                                        {97, 96}, {500, 500}, {1000, 300}, {300, 1000}};
        const std::size_t zeros[] = {0, 0, 1, 63, 64, 70, 133};
        for (std::size_t lq = 0; lq <= 5; ++lq)
            for (std::size_t lb = 1; lb <= 5; ++lb)
                for (std::size_t zero : zeros)
                {
                    const BigInteger b = BigMath::Multiply(Signed(random, lb), PowerOfTwo(zero));
                    const BigInteger a = BigMath::Multiply(Signed(random, lq), b);
                    std::printf("divx %s %s %s\n", Text(a).c_str(), Text(b).c_str(), Text(BigMath::DivideExact(a, b)).c_str());
                }
        for (auto const &shape : exact)
            if (shape[0] + shape[1] <= most)
                for (std::size_t zero : zeros)
                {
                    const BigInteger b = BigMath::Multiply(Signed(random, shape[1]), PowerOfTwo(zero));
                    const BigInteger a = BigMath::Multiply(Signed(random, shape[0]), b);
                    std::printf("divx %s %s %s\n", Text(a).c_str(), Text(b).c_str(), Text(BigMath::DivideExact(a, b)).c_str());
                }

        const double doubles[] = {0.0, -0.0, 0.5, -0.99, 1.0, -1.0, 1.5, 2.5, -3.7, 123456789.987, 4503599627370496.0,
                                  9007199254740992.0, 9007199254740993.0, 18446744073709551616.0, -1e19, 1e30, 6.02e23,
                                  1e-300, 4.9e-324, 1.7976931348623157e308, -1.2345e200, 3.999999999999999};
        for (double value : doubles)
        {
            std::uint64_t bits;
            std::memcpy(&bits, &value, sizeof bits);
            const std::string whole = Text(BigMath::BigIntegerBuilder::From(static_cast<long double>(value)));
            std::printf("f64 %llx %s\n", static_cast<unsigned long long>(bits), whole.c_str());
            // Both wider formats hold every such number exactly, so the answer is the library's here too.
            int exponent = 0;
            const double part = std::frexp(std::fabs(value), &exponent);
            const std::uint64_t mantissa = static_cast<std::uint64_t>(std::ldexp(part, 64));
            const unsigned top = (std::signbit(value) ? 0x8000u : 0u) | (mantissa ? exponent - 1 + 16383 : 0);
            Wide(top, mantissa, whole);
        }

        // Numbers that only the wider formats hold. The library's type has 64 bits where this was written, so
        // these answers are its shifts of the digits, and Python checks them by fractions.
        const unsigned exponents[] = {0, 1, 16382, 16383, 16384, 16400, 16445, 16446, 16447, 16494, 16495, 16496,
                                      16510, 16575, 17000, 20001, 32766, 32767};
        for (unsigned exponent : exponents)
            for (int round = 0; round < 12; ++round)
            {
                const std::uint64_t low = round == 0 ? 0 : round == 1 ? ~0ull : random.Next();
                const std::uint64_t mantissa = 1ull << 63 | (round == 0 ? 0 : round == 1 ? ~0ull : random.Next());
                const unsigned top = exponent | (round % 2 ? 0x8000u : 0u);
                // Digits before the point, of 128: none are whole below 2^0.
                const auto whole = [&](const BigInteger &digits) {
                    if (exponent == 32767) return std::string("none");
                    if (exponent < 16383) return std::string("0");
                    const std::size_t up = exponent - 16383;
                    BigInteger magnitude = BigMath::Divide(BigMath::Multiply(digits, PowerOfTwo(up)), PowerOfTwo(127));
                    const std::string text = Text(magnitude);
                    return top >> 15 && text != "0" ? "-" + text : text;
                };
                std::printf("f80 %x %llx %s\n", top, static_cast<unsigned long long>(mantissa),
                            whole(BigInteger(std::vector<DataT>{0, mantissa}, false)).c_str());
                // An 80-bit number without its leading 1 is refused, unless its exponent is 0.
                std::printf("f80 %x %llx %s\n", top, static_cast<unsigned long long>(mantissa << 1 >> 1),
                            exponent == 0 ? "0" : "none");
                // The 113 digits of a 128-bit number are the top ones.
                const std::uint64_t kept = low >> 15 << 15;
                std::printf("f128 %llx%016llx %s\n",
                            static_cast<unsigned long long>(std::uint64_t(top) << 48 | mantissa << 1 >> 16),
                            static_cast<unsigned long long>(mantissa << 49 | kept >> 15),
                            whole(BigInteger(std::vector<DataT>{kept, mantissa}, false)).c_str());
            }

        // Powers of ten and their neighbours, whose text is one digit and then zeros, or all nines.
        const std::size_t places[] = {1, 2, 7, 8, 9, 18, 19, 20, 37, 38, 39, 57, 76, 77, 95, 152, 300, 570, 589,
                                      607, 608, 609, 627, 1215, 1216, 1217, 2431, 2432, 2433, 5000, 9728, 9729,
                                      20000};
        BigInteger power = Small(1);
        std::size_t reached = 0;
        for (std::size_t place : places)
        {
            if (place > 19 * most)
                break;
            for (; reached < place; ++reached)
                power = BigMath::Multiply(power, Small(10));
            Decimal(power);
            Decimal(BigMath::Subtract(power, Small(1)));
            Decimal(BigMath::Add(power, Small(1)));
            Decimal(BigMath::Subtract(Small(0), power));
        }
    }

    BigInteger Unsigned(Random &random, std::size_t limbs) { return Number(random, limbs); }

    BigInteger Words(std::initializer_list<DataT> limbs) { return BigInteger(std::vector<DataT>(limbs), false); }

    void PowModLine(BigInteger const &base, BigInteger const &exponent, BigInteger const &modulus)
    {
        std::printf("powmod %s %s %s %s\n", Text(base).c_str(), Text(exponent).c_str(), Text(modulus).c_str(),
                    Text(BigMath::PowMod(base, exponent, modulus)).c_str());
    }

    void Gcds(BigInteger const &a, BigInteger const &b)
    {
        std::printf("gcd %s %s %s\n", Text(a).c_str(), Text(b).c_str(), Text(BigMath::Gcd(a, b)).c_str());
        const auto result = BigMath::ExtendedGcd(a, b);
        std::printf("xgcd %s %s %s %s %s\n", Text(a).c_str(), Text(b).c_str(), Text(result.gcd).c_str(),
                    Text(result.x).c_str(), Text(result.y).c_str());
    }

    void Prime(BigInteger const &n)
    {
        std::printf("prime %s %d\n", Text(n).c_str(), BigMath::IsProbablePrime(n) ? 1 : 0);
    }

    void NextPrime(BigInteger const &n)
    {
        std::printf("nextprime %s %s\n", Text(n).c_str(), Text(BigMath::NextProbablePrime(n)).c_str());
    }

    void Sqrt(BigInteger const &n)
    {
        const auto [root, rest] = BigMath::SqrtRem(n);
        std::printf("sqrt %s %s %s\n", Text(n).c_str(), Text(root).c_str(), Text(rest).c_str());
    }

    void Root(BigInteger const &n, unsigned degree)
    {
        const auto [root, rest] = BigMath::RootRem(n, degree);
        std::printf("root %s %u %s %s\n", Text(n).c_str(), degree, Text(root).c_str(), Text(rest).c_str());
    }

    BigInteger Power(BigInteger const &a, unsigned exponent)
    {
        BigInteger power = Small(1);
        for (unsigned i = 0; i < exponent; ++i)
            power = BigMath::Multiply(power, a);
        return power;
    }

    std::uint64_t WordGcd(std::uint64_t a, std::uint64_t b)
    {
        while (b != 0)
        {
            const std::uint64_t rest = a % b;
            a = b;
            b = rest;
        }
        return a;
    }

    std::string List(std::vector<DataT> const &words)
    {
        std::string text;
        char buffer[20];
        for (std::size_t i = 0; i < words.size(); ++i)
        {
            std::snprintf(buffer, sizeof buffer, "%s%llx", i ? "," : "", static_cast<unsigned long long>(words[i]));
            text += buffer;
        }
        return text;
    }

    void Crt(Random &random, std::size_t count, bool wide)
    {
        // Moduli without common factors, some of them not prime.
        std::vector<DataT> moduli;
        while (moduli.size() < count)
        {
            DataT candidate = wide ? random.Next() | 1 : 2 + random.Below(5000);
            if (candidate < 2)
                continue;
            bool coprime = true;
            for (DataT modulus : moduli)
                coprime = coprime && WordGcd(candidate, modulus) == 1;
            if (coprime)
                moduli.push_back(candidate);
        }
        const BigMath::ChineseRemainderPlan plan{std::span<const DataT>(moduli)};
        const std::size_t sizes[] = {0, 1, count / 2, count, count + 2};
        for (std::size_t size : sizes)
        {
            const BigInteger value = Signed(random, size);
            const std::vector<DataT> residues = plan.Reduce(value);
            std::printf("crt %s %s %s %s\n", List(moduli).c_str(), Text(value).c_str(), List(residues).c_str(),
                        Text(plan.Reconstruct(std::span<const DataT>(residues))).c_str());
        }
        std::vector<DataT> residues(count);
        for (DataT &residue : residues)
            residue = random.Next();
        std::printf("crtx %s %s %s\n", List(moduli).c_str(), List(residues).c_str(),
                    Text(plan.Reconstruct(std::span<const DataT>(residues))).c_str());
    }

    void Rational(BigInteger const &residue, BigInteger const &modulus, BigInteger const &nBound, BigInteger const &dBound)
    {
        const auto result = BigMath::ReconstructRational(residue, modulus, nBound, dBound);
        std::printf("ratrec %s %s %s %s %s\n", Text(residue).c_str(), Text(modulus).c_str(), Text(nBound).c_str(),
                    Text(dBound).c_str(),
                    result ? (Text(result->numerator) + " " + Text(result->denominator)).c_str() : "none");
    }

    void TheoryGroup(Random &random, std::size_t most)
    {
        // Powers: odd and even moduli, the modulus 1, and the exponents 0, 1 and 2.
        for (std::size_t lm = 1; lm <= 6; ++lm)
            for (std::size_t le = 0; le <= 3; ++le)
                for (int repeat = 0; repeat < 4; ++repeat)
                {
                    BigInteger modulus = Unsigned(random, lm);
                    if (repeat % 2 == 0)
                        modulus = BigMath::Add(BigMath::Multiply(modulus, Small(2)), Small(1));
                    PowModLine(Signed(random, random.Below(8)), Unsigned(random, le), modulus);
                }
        for (DataT exponent : {0, 1, 2, 3, 15, 16, 17, 255})
        {
            PowModLine(Signed(random, 3), Small(exponent), Unsigned(random, 2));
            PowModLine(Signed(random, 3), Small(exponent), Small(1));
            PowModLine(Small(0), Small(exponent), BigMath::Add(Unsigned(random, 3), Unsigned(random, 3)));
        }
        // Exponents around the lengths where the port's window widens, and with few ones or nothing but ones.
        for (std::size_t length : {7, 8, 23, 24, 79, 80, 239, 240, 671, 672, 1791, 1792})
            for (std::size_t lm : {1, 2, 5})
            {
                const BigInteger modulus = BigMath::Add(BigMath::Multiply(Unsigned(random, lm), Small(2)), Small(1));
                const BigInteger power = PowerOfTwo(length);
                PowModLine(Signed(random, lm), BigMath::Subtract(power, Small(1)), modulus);
                PowModLine(Signed(random, lm), BigMath::Add(power, Small(1)), modulus);
                PowModLine(Signed(random, lm), BigMath::Divide(BigMath::Multiply(power, Small(random.Below(1u << 30) + (1u << 30))), Small(1u << 31)), modulus);
            }
        // Odd moduli just below a power of the radix, where sums carry out of the top limb.
        for (std::size_t lm : {1, 2, 3, 5, 15, 16, 17, 18, 20})
            for (int repeat = 0; repeat < 4; ++repeat)
                PowModLine(Signed(random, lm), Unsigned(random, 2), BigMath::Subtract(PowerOfTwo(64 * lm), Small(2 * random.Below(1u << 30) + 1)));
        // A long random exponent, whose windows take every entry of the widest table.
        for (std::size_t lm : {1, 2, 5, 17})
            PowModLine(Signed(random, lm), Unsigned(random, 30), BigMath::Subtract(PowerOfTwo(64 * lm), Small(59)));
        // Moduli around the length up to which the port reduces a product as it computes it.
        for (std::size_t lm = 14; lm <= 18; ++lm)
            for (int repeat = 0; repeat < 4; ++repeat)
                PowModLine(Signed(random, lm), Unsigned(random, 2), BigMath::Add(BigMath::Multiply(Unsigned(random, lm), Small(2)), Small(1)));
        if (most >= 40)
        {
            PowModLine(Signed(random, 40), Unsigned(random, 2), BigMath::Add(BigMath::Multiply(Unsigned(random, 40), Small(2)), Small(1)));
            PowModLine(Signed(random, 20), Unsigned(random, 2), BigMath::Multiply(Unsigned(random, 20), Small(2)));
            PowModLine(Signed(random, 70), Unsigned(random, 16), BigMath::Add(BigMath::Multiply(Unsigned(random, 32), Small(2)), Small(1)));
        }

        // One-word pairs, the cases of the single-word extended GCD: zero, units, the edges of 2^63 and
        // 2^64 - 1, exact multiples and adjacent Fibonacci numbers, with every pair of signs.
        const DataT words[] = {0, 1, 2, 3, 5, 6, 8, 12, 1000000007, 13, 4294967296, DataT(1) << 63,
                               (DataT(1) << 63) - 1, (DataT(1) << 63) + 1, ~DataT(0) - 1, ~DataT(0),
                               7540113804746346429ull, 12200160415121876738ull};
        for (DataT x : words)
            for (DataT y : words)
                for (int signs = 0; signs < 4; ++signs)
                    Gcds(BigInteger(std::vector<DataT>{x}, (signs & 1) != 0 && x != 0),
                         BigInteger(std::vector<DataT>{y}, (signs & 2) != 0 && y != 0));

        // Common divisors: all small lengths, a shared factor, a long run of steps, and one zero.
        for (std::size_t la = 0; la <= 6; ++la)
            for (std::size_t lb = 0; lb <= 6; ++lb)
                for (int repeat = 0; repeat < 3; ++repeat)
                    Gcds(Signed(random, la), Signed(random, lb));
        const std::size_t pairs[][3] = {{10, 10, 3}, {40, 3, 2}, {3, 40, 2}, {60, 60, 20}, {100, 37, 5}, {200, 190, 0}, {400, 400, 100}};
        for (auto const &pair : pairs)
            if (pair[0] + pair[2] <= most)
            {
                const BigInteger shared = Unsigned(random, pair[2] == 0 ? 1 : pair[2]);
                Gcds(BigMath::Multiply(Signed(random, pair[0]), shared), BigMath::Multiply(Signed(random, pair[1]), shared));
            }
        {
            // Neighbours in Fibonacci's sequence take the most steps for their size.
            BigInteger a = Small(1), b = Small(1);
            for (int i = 0; i < 700; ++i)
            {
                BigInteger next = BigMath::Add(a, b);
                a = b;
                b = next;
                if (i % 100 == 99)
                {
                    Gcds(b, a);
                    Gcds(a, b);
                }
            }
            Gcds(a, a);
        }
        // Long numbers, where the half-GCD takes over: the divisor alone, since the coefficients cost more.
        const std::size_t longs[][3] = {{250, 250, 30}, {600, 590, 1}, {1500, 1500, 400}, {3000, 2000, 0}, {5000, 5000, 37}};
        for (auto const &pair : longs)
            if (pair[0] + pair[2] <= most)
            {
                const BigInteger shared = Unsigned(random, pair[2] == 0 ? 1 : pair[2]);
                const BigInteger a = BigMath::Multiply(Signed(random, pair[0]), shared);
                const BigInteger b = BigMath::Multiply(Signed(random, pair[1]), shared);
                std::printf("gcd %s %s %s\n", Text(a).c_str(), Text(b).c_str(), Text(BigMath::Gcd(a, b)).c_str());
            }

        // Primes: every small number, random limbs, known primes and known pretenders.
        for (DataT n = 0; n < 300; ++n)
            Prime(Small(n));
        Prime(BigMath::Subtract(Small(0), Small(7)));
        for (int repeat = 0; repeat < 60; ++repeat)
            Prime(Small(random.Next() | 1));
        for (DataT n : {DataT{561}, DataT{1729}, DataT{3215031751ULL}, DataT{3825123056546413051ULL}, DataT{18446744073709551557ULL},
                        DataT{18446744073709551556ULL}, DataT{18446744073709551615ULL}, DataT{2305843009213693951ULL},
                        DataT{4294967297ULL}, DataT{1000000007ULL}, DataT{999999999989ULL}, DataT{341550071728321ULL}})
            Prime(Small(n));
        const unsigned mersenne[] = {61, 67, 89, 107, 127, 257, 521, 607};
        for (unsigned exponent : mersenne)
            Prime(BigMath::Subtract(PowerOfTwo(exponent), Small(1)));
        Prime(BigMath::Multiply(BigMath::Subtract(PowerOfTwo(89), Small(1)), BigMath::Subtract(PowerOfTwo(107), Small(1))));
        Prime(BigMath::Multiply(Words({18446744073709551557ULL}), Words({18446744073709551533ULL})));
        Prime(BigMath::Add(PowerOfTwo(64), Small(13)));
        for (std::size_t limbs = 2; limbs <= 4; ++limbs)
            for (int repeat = 0; repeat < 6; ++repeat)
                Prime(BigMath::Add(BigMath::Multiply(Unsigned(random, limbs), Small(2)), Small(1)));

        for (DataT n = 0; n < 40; ++n)
            NextPrime(Small(n));
        NextPrime(BigMath::Subtract(Small(0), Small(100)));
        NextPrime(Small(18446744073709551556ULL));
        NextPrime(Small(18446744073709551557ULL));
        NextPrime(Small(18446744073709551615ULL));
        for (std::size_t limbs = 1; limbs <= 4; ++limbs)
            for (int repeat = 0; repeat < 4; ++repeat)
                NextPrime(Unsigned(random, limbs));
        NextPrime(Unsigned(random, 8));

        // Roots: random numbers, and exact powers with their neighbours.
        for (std::size_t limbs = 0; limbs <= 9; ++limbs)
            for (int repeat = 0; repeat < 4; ++repeat)
                Sqrt(Unsigned(random, limbs));
        const std::size_t lengths[] = {1, 2, 3, 5, 10, 33, 50, 200, 1000};
        for (std::size_t limbs : lengths)
        {
            if (2 * limbs > most)
                break;
            const BigInteger root = Unsigned(random, limbs);
            const BigInteger square = BigMath::Multiply(root, root);
            Sqrt(square);
            Sqrt(BigMath::Subtract(square, Small(1)));
            Sqrt(BigMath::Add(square, Small(1)));
            Sqrt(BigMath::Add(square, BigMath::Multiply(root, Small(2))));
            Sqrt(Unsigned(random, 2 * limbs - 1));
        }
        for (unsigned exponent : {0u, 1u, 2u, 63u, 64u, 65u, 126u, 127u, 128u, 129u, 130u, 255u, 256u, 257u, 1000u, 1001u})
        {
            Sqrt(PowerOfTwo(exponent));
            Sqrt(BigMath::Subtract(PowerOfTwo(exponent), Small(1)));
        }

        const unsigned degrees[] = {1, 2, 3, 4, 5, 7, 10, 64, 100};
        for (unsigned degree : degrees)
        {
            for (std::size_t limbs = 0; limbs <= 5; ++limbs)
            {
                BigInteger n = Signed(random, limbs);
                if (n.IsNegative() && degree % 2 == 0)
                    n = BigMath::Subtract(Small(0), n);
                Root(n, degree);
            }
            if (degree >= 3 && 40 <= most)
            {
                Root(Unsigned(random, 40), degree);
                const BigInteger root = Unsigned(random, 1 + random.Below(3));
                const BigInteger power = Power(root, degree);
                Root(power, degree);
                Root(BigMath::Subtract(power, Small(1)), degree);
                Root(BigMath::Add(power, Small(1)), degree);
                if (degree % 2 == 1)
                {
                    Root(BigMath::Subtract(Small(0), power), degree);
                    Root(BigMath::Subtract(Small(1), power), degree);
                    Root(BigMath::Subtract(Small(0), BigMath::Add(power, Small(1))), degree);
                }
            }
        }
        if (300 <= most)
            Root(Unsigned(random, 300), 3);

        for (unsigned n = 0; n <= 30; ++n)
            std::printf("fact %u %s\n", n, Text(BigMath::Factorial(n)).c_str());
        // The port goes over to the primes at 512.
        for (unsigned n : {50u, 100u, 255u, 256u, 257u, 511u, 512u, 513u, 1000u, 1023u, 1024u, 5000u, 20000u})
            std::printf("fact %u %s\n", n, Text(BigMath::Factorial(n)).c_str());

        for (unsigned n = 0; n <= 12; ++n)
            for (unsigned k = 0; k <= n + 1; ++k)
                std::printf("binom %u %u %s\n", n, k, Text(BigMath::Binomial(n, k)).c_str());
        const unsigned long long choices[][2] = {{50, 25}, {100, 3}, {64, 32}, {65, 32}, {1000, 500}, {5000, 31}, {5000, 32},
                                                 {5000, 40}, {5000, 2500}, {100000, 31}, {100000, 33}, {100000, 99960},
                                                 {100000, 50000}, {1ULL << 31, 5}, {4294967295ULL, 3}, {4294967295ULL, 2},
                                                 {20000000, 2000}, {16777216, 100}, {16777217, 100}};
        for (auto const &choice : choices)
            std::printf("binom %llu %llu %s\n", choice[0], choice[1],
                        Text(BigMath::Binomial(static_cast<BigMath::UInt>(choice[0]), static_cast<BigMath::UInt>(choice[1]))).c_str());

        // Around the squares of primes, where a prime's carry is decided by one digit, and around 32, the
        // small-k cutoff: each n is p² - 1, p² or p² + 1, with k at both ends and near the middle.
        for (unsigned long long p : {2ULL, 3ULL, 5ULL, 7ULL, 11ULL, 13ULL, 31ULL, 61ULL, 127ULL, 251ULL, 509ULL, 1021ULL, 4093ULL})
            for (unsigned long long n : {p * p - 1, p * p, p * p + 1})
                for (unsigned long long k : {1ULL, 2ULL, 31ULL, 32ULL, 33ULL, n / 3, n / 2})
                    if (k <= n && (n <= 300000ULL || k <= 40))
                        std::printf("binom %llu %llu %s\n", n, k,
                                    Text(BigMath::Binomial(static_cast<BigMath::UInt>(n), static_cast<BigMath::UInt>(k))).c_str());
        for (unsigned long long n : {16777215ULL, 16777216ULL, 16777217ULL})
            for (unsigned long long k : {31ULL, 32ULL, 33ULL, 1000ULL})
                std::printf("binom %llu %llu %s\n", n, k,
                            Text(BigMath::Binomial(static_cast<BigMath::UInt>(n), static_cast<BigMath::UInt>(k))).c_str());

        for (std::size_t count : {1, 2, 3, 4, 7, 8, 9, 33, 100})
        {
            Crt(random, count, false);
            Crt(random, count, true);
        }

        // Fractions: ones that are there to be found, and residues at random.
        for (std::size_t limbs = 1; limbs <= 6; ++limbs)
            for (int repeat = 0; repeat < 8; ++repeat)
            {
                BigInteger modulus = BigMath::Add(Unsigned(random, limbs), Small(3));
                const auto [half, ignored] = BigMath::DivideAndRemainder(BigMath::Subtract(modulus, Small(1)), Small(2));
                const auto [dBoundRaw, ignored2] = BigMath::SqrtRem(half);
                BigInteger dBound = repeat % 3 == 0 ? Small(1 + random.Below(1000)) : dBoundRaw;
                if (dBound.Zero() || BigMath::Multiply(dBound, Small(2)).CompareTo(modulus) >= 0)
                    dBound = Small(1);
                const auto [nBound, ignored3] = BigMath::DivideAndRemainder(half, dBound);
                // A fraction within the bounds, and its residue where the denominator has an inverse.
                const BigInteger numerator = BigMath::DivideAndRemainder(Signed(random, limbs + 1), BigMath::Add(nBound, Small(1))).second;
                const BigInteger denominator = BigMath::Add(BigMath::DivideAndRemainder(Unsigned(random, limbs + 1), dBound).second, Small(1));
                const auto inverse = BigMath::ExtendedGcd(denominator, modulus);
                if (inverse.gcd.CompareTo(Small(1)) == 0)
                    Rational(BigMath::Multiply(numerator, inverse.x), modulus, nBound, dBound);
                Rational(Signed(random, limbs), modulus, nBound, dBound);
                Rational(Small(0), modulus, nBound, dBound);
                Rational(Unsigned(random, limbs), modulus, Small(0), dBound);
            }
    }

    using BigMath::BigDecimal;
    using BigMath::RoundingMode;

    std::string Fields(BigDecimal const &d)
    {
        return Text(d.UnscaledValue()) + " " + std::to_string(d.Scale());
    }

    BigDecimal Decimal(Random &random, std::size_t limbs)
    {
        return BigDecimal(Signed(random, limbs), static_cast<int>(random.Below(46)) - 5);
    }

    void Evaluate(std::string const &expression)
    {
        std::string result;
        try
        {
            result = Text(BigMath::ExpressionEvaluator().Eval(expression.c_str()));
        }
        catch (std::exception const &)
        {
            result = "error";
        }
        std::printf("eval %s %s\n", result.c_str(), expression.c_str());
    }

    std::string Expression(Random &random, int depth)
    {
        if (depth == 0 || random.Below(4) == 0)
        {
            const std::uint64_t kind = random.Below(5);
            if (kind == 0)
                return std::to_string(random.Below(10));
            if (kind == 1)
                return BigMath::ToString(Number(random, 1 + random.Below(3)));
            return std::to_string(random.Below(100000));
        }
        const char operators[] = {'+', '-', '*', '/', '%', '^', '+', '-', '*'};
        const char op = operators[random.Below(sizeof operators)];
        std::string left = Expression(random, depth - 1);
        std::string right = op == '^' ? std::to_string(random.Below(7)) : Expression(random, depth - 1);
        if (random.Below(3) == 0)
            left = "(" + left + ")";
        if (random.Below(3) == 0)
            right = "(" + right + ")";
        std::string text = left + (random.Below(2) ? " " : "") + op + (random.Below(2) ? " " : "") + right;
        if (random.Below(6) == 0)
            text = "-(" + text + ")";
        return text;
    }

    void DecimalGroup(Random &random)
    {
        for (std::size_t limbs = 0; limbs <= 4; ++limbs)
            for (int repeat = 0; repeat < 12; ++repeat)
            {
                const BigDecimal a = Decimal(random, limbs);
                const BigDecimal b = Decimal(random, random.Below(4));
                std::printf("dstr %s %s\n", Fields(a).c_str(), a.ToPlainString().c_str());
                std::printf("dparse %s %s\n", a.ToPlainString().c_str(), Fields(BigDecimal::FromString(a.ToPlainString())).c_str());
                std::printf("dadd %s %s %s\n", Fields(a).c_str(), Fields(b).c_str(), Fields(a.Add(b)).c_str());
                std::printf("dsub %s %s %s\n", Fields(a).c_str(), Fields(b).c_str(), Fields(a.Subtract(b)).c_str());
                std::printf("dmul %s %s %s\n", Fields(a).c_str(), Fields(b).c_str(), Fields(a.Multiply(b)).c_str());
                std::printf("dcmp %s %s %d\n", Fields(a).c_str(), Fields(b).c_str(), a.CompareTo(b) < 0 ? -1 : a.CompareTo(b) > 0 ? 1 : 0);
                std::printf("dcmp %s %s %d\n", Fields(a).c_str(), Fields(a.SetScale(a.Scale() + 3, RoundingMode::DOWN)).c_str(), 0);
                std::printf("dstrip %s %s\n", Fields(a).c_str(), Fields(a.StripTrailingZeros()).c_str());
                const BigDecimal padded = a.SetScale(a.Scale() + static_cast<int>(random.Below(4)), RoundingMode::DOWN);
                std::printf("dstrip %s %s\n", Fields(padded).c_str(), Fields(padded.StripTrailingZeros()).c_str());
                for (int mode = 0; mode < 7; ++mode)
                {
                    const int scale = static_cast<int>(random.Below(34)) - 3;
                    if (!b.IsZero())
                        std::printf("ddiv %s %s %d %d %s\n", Fields(a).c_str(), Fields(b).c_str(), scale, mode,
                                    Text(a.Divide(b, scale, static_cast<RoundingMode>(mode)).UnscaledValue()).c_str());
                    const int newScale = a.Scale() - static_cast<int>(random.Below(8)) + 2;
                    std::printf("dscale %s %d %d %s\n", Fields(a).c_str(), newScale, mode,
                                Text(a.SetScale(newScale, static_cast<RoundingMode>(mode)).UnscaledValue()).c_str());
                }
            }
        // Halves, where the ways to round part.
        for (int repeat = 0; repeat < 40; ++repeat)
        {
            const BigInteger whole = Signed(random, random.Below(3));
            const BigDecimal half(BigMath::Add(BigMath::Multiply(whole, Small(10)), whole.IsNegative() ? BigMath::Subtract(Small(0), Small(5)) : Small(5)), 3);
            const BigDecimal odd(BigMath::Add(BigMath::Multiply(whole, Small(2)), Small(1)), 0);
            for (int mode = 0; mode < 7; ++mode)
            {
                std::printf("dscale %s %d %d %s\n", Fields(half).c_str(), 2, mode,
                            Text(half.SetScale(2, static_cast<RoundingMode>(mode)).UnscaledValue()).c_str());
                std::printf("ddiv %s %s %d %d %s\n", Fields(odd).c_str(), Fields(BigDecimal(Small(2), 0)).c_str(), 0, mode,
                            Text(odd.Divide(BigDecimal(Small(2), 0), 0, static_cast<RoundingMode>(mode)).UnscaledValue()).c_str());
            }
        }
        for (char const *text : {"0", "-0", "+1", "1.5", "-.5", "5.", "0012.3400", "1e3", "1E-3", "-1.25e+2", "123.456e-2",
                                 "0.000", "0e5", "1e0", "9999999999999999999999.9999999999"})
            std::printf("dparse %s %s\n", text, Fields(BigDecimal::FromString(text)).c_str());

        for (char const *text : {"1+2*3", "(1+2)*3", "2^10", "2^3^2", "-2^2", "-(2^2)", "7/2", "-7/2", "7/-2", "7%3", "-7%3",
                                 "7%-3", "1_000_000*3", "0xff+1", "0b1011*2", "10 - 4 - 3", "100/10/5", "2*3^2", "+5",
                                 "--5", "((((1))))", "2^0", "0^0", "12345678901234567890123456789*98765432109876543210",
                                 "1/0", "5%0", "2^-1", "(1+2", "1+", "", "1 2", "abc", "1+*2", ")", "3 # a comment"})
            Evaluate(text);
        for (int repeat = 0; repeat < 400; ++repeat)
            Evaluate(Expression(random, 1 + static_cast<int>(random.Below(4))));
    }
}

int main(int argc, char **argv)
{
    const std::string group = argc > 1 ? argv[1] : "core";
    // The largest length, in limbs.
    const std::size_t most = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1024;
    Random random{0x6269676d617468ULL};

    if (group == "core")
        CoreGroup(random, most);
    else if (group == "signed")
        SignedGroup(random, most);
    else if (group == "theory")
        TheoryGroup(random, most);
    else if (group == "decimal")
        DecimalGroup(random);
    else
    {
        std::fprintf(stderr, "usage: vectors core|signed|theory|decimal [MOST]\n");
        return 2;
    }
    return 0;
}
