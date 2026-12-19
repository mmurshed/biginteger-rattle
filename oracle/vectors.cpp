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
//
// The first argument names a group of operations and the second the largest length in limbs. The numbers
// come from a fixed seed, so two runs print the same text. Lengths follow the library's dispatch
// thresholds, so that each algorithm computes some of the lines.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "biginteger/BigInteger.h"
#include "biginteger/ops/Operations.h"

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
        const std::size_t lengths[] = {100, 127, 128, 129, 200, 333, 500, 1000, 2000, 3000, 5000, 8000};
        for (std::size_t la : lengths)
            if (la <= most)
                for (int repeat = 0; repeat < 2; ++repeat)
                    Decimal(Signed(random, la));

        // Powers of ten and their neighbours, whose text is one digit and then zeros, or all nines.
        const std::size_t places[] = {1, 2, 18, 19, 20, 37, 38, 39, 57, 76, 77, 95, 152, 300, 570, 589, 607,
                                      608, 609, 627, 1216, 1217, 2432, 5000, 9728, 9729, 20000};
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
    else
    {
        std::fprintf(stderr, "usage: vectors core|signed [MOST]\n");
        return 2;
    }
    return 0;
}
