// Times the C++ library or GNU MP for `tools/bench.py`.
//
//   bench bigmath|gmp MILLISECONDS
//
// The operands, the operations and the output are those of `bench/src/main.rs`, which says what they
// are. Keep the two files in step.

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

#include <gmp.h>

#include "biginteger/BigInteger.h"
#include "biginteger/common/Parser.h"
#include "biginteger/ops/Operations.h"

using BigMath::BigInteger;
using Limbs = std::vector<std::uint64_t>;

static_assert(GMP_NUMB_BITS == 64, "the checksums need limbs of 64 bits");

namespace
{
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

        Limbs Number(std::size_t limbs)
        {
            Limbs list(limbs);
            for (auto &limb : list)
                limb = Next();
            list.back() |= 1;
            return list;
        }
    };

    struct Hash
    {
        std::uint64_t value = 0xcbf29ce484222325ULL;
        void Add(std::uint64_t word) { value = (value ^ word) * 0x100000001b3ULL; }
    };

    template <class T>
    void Keep(T const &value)
    {
        asm volatile("" : : "r"(&value) : "memory");
    }

    template <class Work>
    double Time(std::uint64_t milliseconds, Work work)
    {
        using Clock = std::chrono::steady_clock;
        const std::uint64_t least = milliseconds * 1000000;
        std::uint64_t count = 1;
        for (;;)
        {
            const auto start = Clock::now();
            for (std::uint64_t i = 0; i < count; ++i)
                work();
            const auto took = static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start).count());
            if (took >= least)
                return static_cast<double>(took) / static_cast<double>(count);
            const auto wanted = static_cast<std::uint64_t>(
                static_cast<double>(least) * 1.2 / static_cast<double>(std::max<std::uint64_t>(took, 1)) * static_cast<double>(count));
            count = std::clamp(wanted, count + 1, count * 100);
        }
    }

    std::uint64_t HashText(char const *text)
    {
        Hash hash;
        for (; *text; ++text)
            hash.Add(static_cast<unsigned char>(*text));
        return hash.value;
    }

    std::uint64_t RotateLeft(std::uint64_t x) { return (x << 1) | (x >> 63); }

    struct BigMathLibrary
    {
        using Number = BigInteger;

        static std::uint64_t HashOf(Number const &a)
        {
            Hash hash;
            const auto limbs = a.Limbs();
            std::size_t n = limbs.size();
            while (n > 0 && limbs[n - 1] == 0)
                --n;
            for (std::size_t i = 0; i < n; ++i)
                hash.Add(limbs[i]);
            return hash.value;
        }

        static Number Of(Limbs const &limbs)
        {
            return Number(std::vector<BigMath::DataT>(limbs.begin(), limbs.end()), false);
        }

        // Times a call that returns its result, and hashes one.
        template <class Call, class HashResult>
        static void Run(std::uint64_t ms, Call call, HashResult hashResult, double &time, std::uint64_t &hash)
        {
            time = Time(ms, [&] { auto r = call(); Keep(r); });
            hash = hashResult(call());
        }

        static bool Operation(std::string const &op, std::size_t n, std::size_t m, std::uint64_t ms, Random random,
                              double &time, std::uint64_t &hash)
        {
            const auto one = [](Number const &r) { return HashOf(r); };
            if (op == "add" || op == "sub" || op == "mul" || op == "div" || op == "gcd" || op == "xgcd")
            {
                Number a = Of(random.Number(n)), b = Of(random.Number(m));
                if (op == "add")
                    Run(ms, [&] { Keep(a); return BigMath::Add(a, b); }, one, time, hash);
                else if (op == "sub")
                    Run(ms, [&] { Keep(a); return BigMath::Subtract(a, b); }, one, time, hash);
                else if (op == "mul")
                    Run(ms, [&] { Keep(a); return BigMath::Multiply(a, b); }, one, time, hash);
                else if (op == "div")
                    Run(ms, [&] { Keep(a); return BigMath::DivideAndRemainder(a, b); },
                        [](auto const &r) { return HashOf(r.first) ^ RotateLeft(HashOf(r.second)); }, time, hash);
                else if (op == "gcd")
                {
                    const Number c = Of(random.Number(std::max<std::size_t>(m / 4, 1)));
                    a = BigMath::Multiply(a, c);
                    b = BigMath::Multiply(b, c);
                    Run(ms, [&] { Keep(a); return BigMath::Gcd(a, b); }, one, time, hash);
                }
                else
                    Run(ms, [&] { Keep(a); return BigMath::ExtendedGcd(a, b); },
                        [](auto const &r) { return HashOf(r.gcd); }, time, hash);
            }
            else if (op == "sqr")
            {
                const Number a = Of(random.Number(n));
                Run(ms, [&] { Keep(a); return BigMath::Multiply(a, a); }, one, time, hash);
            }
            else if (op == "divexact")
            {
                const Number b = Of(random.Number(m));
                const Number a = BigMath::Multiply(Of(random.Number(n - m)), b);
                Run(ms, [&] { Keep(a); return BigMath::DivideExact(a, b); }, one, time, hash);
            }
            else if (op == "powmod")
            {
                const Number base = Of(random.Number(n)), exponent = Of(random.Number(m)), half = Of(random.Number(n));
                const Number modulus = BigMath::Add(BigMath::Add(half, half), Of({1}));
                Run(ms, [&] { Keep(base); return BigMath::PowMod(base, exponent, modulus); }, one, time, hash);
            }
            else if (op == "sqrt")
            {
                const Number a = Of(random.Number(n));
                Run(ms, [&] { Keep(a); return BigMath::SqrtRem(a); },
                    [](auto const &r) { return HashOf(r.second); }, time, hash);
            }
            else if (op == "print")
            {
                const Number a = Of(random.Number(n));
                Run(ms, [&] { Keep(a); return BigMath::ToString(a); },
                    [](std::string const &r) { return HashText(r.c_str()); }, time, hash);
            }
            else if (op == "parse")
            {
                const std::string text = BigMath::ToString(Of(random.Number(n)));
                Run(ms, [&] { Keep(text); return BigMath::Parse(text.c_str()); }, one, time, hash);
            }
            else if (op == "factorial")
                Run(ms, [&] { Keep(n); return BigMath::Factorial(static_cast<BigMath::UInt>(n)); }, one, time, hash);
            else if (op == "binomial")
                Run(ms, [&] { Keep(n); return BigMath::Binomial(static_cast<BigMath::UInt>(n), static_cast<BigMath::UInt>(m)); },
                    one, time, hash);
            else
                return false;
            return true;
        }
    };

    struct Mpz
    {
        mpz_t z;
        Mpz() { mpz_init(z); }
        explicit Mpz(Limbs const &limbs)
        {
            mpz_init(z);
            mpz_import(z, limbs.size(), -1, 8, 0, 0, limbs.data());
        }
        ~Mpz() { mpz_clear(z); }
        Mpz(Mpz const &) = delete;
        Mpz &operator=(Mpz const &) = delete;

        std::uint64_t HashOf() const
        {
            Hash hash;
            for (std::size_t i = 0; i < mpz_size(z); ++i)
                hash.Add(mpz_getlimbn(z, i));
            return hash.value;
        }
    };

    // Each call makes its result anew, as the other two libraries do.
    struct GmpLibrary
    {
        template <class Call>
        static void Run(std::uint64_t ms, Call call, double &time, std::uint64_t &hash)
        {
            time = Time(ms, [&] { Mpz r; call(r.z); Keep(r); });
            Mpz r;
            call(r.z);
            hash = r.HashOf();
        }

        static bool Operation(std::string const &op, std::size_t n, std::size_t m, std::uint64_t ms, Random random,
                              double &time, std::uint64_t &hash)
        {
            if (op == "add" || op == "sub" || op == "mul" || op == "div" || op == "gcd" || op == "xgcd")
            {
                Mpz a(random.Number(n)), b(random.Number(m));
                if (op == "add")
                    Run(ms, [&](mpz_t r) { mpz_add(r, a.z, b.z); }, time, hash);
                else if (op == "sub")
                    Run(ms, [&](mpz_t r) { mpz_sub(r, a.z, b.z); }, time, hash);
                else if (op == "mul")
                    Run(ms, [&](mpz_t r) { mpz_mul(r, a.z, b.z); }, time, hash);
                else if (op == "div")
                {
                    time = Time(ms, [&] { Mpz q, r; mpz_tdiv_qr(q.z, r.z, a.z, b.z); Keep(q); Keep(r); });
                    Mpz q, r;
                    mpz_tdiv_qr(q.z, r.z, a.z, b.z);
                    hash = q.HashOf() ^ RotateLeft(r.HashOf());
                }
                else if (op == "gcd")
                {
                    const Mpz c(random.Number(std::max<std::size_t>(m / 4, 1)));
                    mpz_mul(a.z, a.z, c.z);
                    mpz_mul(b.z, b.z, c.z);
                    Run(ms, [&](mpz_t r) { mpz_gcd(r, a.z, b.z); }, time, hash);
                }
                else
                    Run(ms, [&](mpz_t r) { Mpz x, y; mpz_gcdext(r, x.z, y.z, a.z, b.z); Keep(x); Keep(y); }, time, hash);
            }
            else if (op == "sqr")
            {
                const Mpz a(random.Number(n));
                Run(ms, [&](mpz_t r) { mpz_mul(r, a.z, a.z); }, time, hash);
            }
            else if (op == "divexact")
            {
                const Mpz b(random.Number(m)), q(random.Number(n - m));
                Mpz a;
                mpz_mul(a.z, q.z, b.z);
                Run(ms, [&](mpz_t r) { mpz_divexact(r, a.z, b.z); }, time, hash);
            }
            else if (op == "powmod")
            {
                const Mpz base(random.Number(n)), exponent(random.Number(m));
                Mpz modulus(random.Number(n));
                mpz_mul_2exp(modulus.z, modulus.z, 1);
                mpz_add_ui(modulus.z, modulus.z, 1);
                Run(ms, [&](mpz_t r) { mpz_powm(r, base.z, exponent.z, modulus.z); }, time, hash);
            }
            else if (op == "sqrt")
            {
                const Mpz a(random.Number(n));
                Run(ms, [&](mpz_t r) { Mpz root; mpz_sqrtrem(root.z, r, a.z); Keep(root); }, time, hash);
            }
            else if (op == "print")
            {
                const Mpz a(random.Number(n));
                void (*release)(void *, std::size_t);
                mp_get_memory_functions(nullptr, nullptr, &release);
                const auto drop = [&](char *text) { release(text, std::strlen(text) + 1); };
                time = Time(ms, [&] { char *text = mpz_get_str(nullptr, 10, a.z); Keep(text); drop(text); });
                char *text = mpz_get_str(nullptr, 10, a.z);
                hash = HashText(text);
                drop(text);
            }
            else if (op == "parse")
            {
                const Mpz a(random.Number(n));
                std::string text(mpz_sizeinbase(a.z, 10) + 2, '\0');
                mpz_get_str(text.data(), 10, a.z);
                Run(ms, [&](mpz_t r) { mpz_set_str(r, text.c_str(), 10); }, time, hash);
            }
            else if (op == "factorial")
                Run(ms, [&](mpz_t r) { mpz_fac_ui(r, n); }, time, hash);
            else if (op == "binomial")
                Run(ms, [&](mpz_t r) { mpz_bin_uiui(r, n, m); }, time, hash);
            else
                return false;
            return true;
        }
    };
}

int main(int argc, char **argv)
{
    if (argc != 3)
    {
        std::fprintf(stderr, "usage: bench bigmath|gmp MILLISECONDS\n");
        return 2;
    }
    const bool gmp = std::string(argv[1]) == "gmp";
    const std::uint64_t ms = std::strtoull(argv[2], nullptr, 10);
    std::string op;
    std::size_t n, m;
    while (std::cin >> op >> n >> m)
    {
        const Random random{0x6269676d617468ULL ^ (static_cast<std::uint64_t>(n) << 32) ^ m};
        double time = 0;
        std::uint64_t hash = 0;
        if (!(gmp ? GmpLibrary::Operation(op, n, m, ms, random, time, hash)
                  : BigMathLibrary::Operation(op, n, m, ms, random, time, hash)))
        {
            std::fprintf(stderr, "unknown operation %s\n", op.c_str());
            return 2;
        }
        std::printf("%s %zu %zu %.2f %llx\n", op.c_str(), n, m, time, static_cast<unsigned long long>(hash));
    }
    return 0;
}
