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
}

int main(int argc, char **argv)
{
    const std::string group = argc > 1 ? argv[1] : "core";
    // The largest length, in limbs.
    const std::size_t most = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1024;
    Random random{0x6269676d617468ULL};

    if (group == "core")
        CoreGroup(random, most);
    else
    {
        std::fprintf(stderr, "usage: vectors core [MOST]\n");
        return 2;
    }
    return 0;
}
