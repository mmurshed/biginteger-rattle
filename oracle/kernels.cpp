// Tests and times the machine code of limbs/specs/Code.antt, which `tools/kernels.py` assembles.
//
// Each result is compared with a plain loop on 128-bit integers. The words around the result must not change,
// nor the registers that a function has to restore.
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <vector>

#include <gmp.h>

#include "biginteger/common/LimbKernels.h"

using Word = std::uint64_t;
using Long = unsigned __int128;

extern "C"
{
    // As Rattle passes slices: an address and a length each.
    Word code_add_n(Word *, std::size_t, const Word *, std::size_t, const Word *, std::size_t);
    Word code_sub_n(Word *, std::size_t, const Word *, std::size_t, const Word *, std::size_t);
    Word code_add_same(Word *, std::size_t, const Word *, std::size_t);
    Word code_sub_same(Word *, std::size_t, const Word *, std::size_t);
    Word code_mul_1(Word *, std::size_t, const Word *, std::size_t, Word);
    Word code_addmul_1(Word *, std::size_t, const Word *, std::size_t, Word);
    Word code_submul_1(Word *, std::size_t, const Word *, std::size_t, Word);

    // Calls `function` with the six words, and sets `*kept` to whether it restored rbx, rbp and r12 to r15.
    Word call_checked(void *function, const Word *arguments, Word *kept);
}

asm(R"(
.intel_syntax noprefix
.text
.globl call_checked
call_checked:
    push rbx
    push rbp
    push r12
    push r13
    push r14
    push r15
    push rdx
    mov rax, rdi
    mov r10, rsi
    mov rdi, [r10]
    mov rsi, [r10 + 8]
    mov rdx, [r10 + 16]
    mov rcx, [r10 + 24]
    mov r8, [r10 + 32]
    mov r9, [r10 + 40]
    mov rbx, 0x1111
    mov rbp, 0x2222
    mov r12, 0x3333
    mov r13, 0x4444
    mov r14, 0x5555
    mov r15, 0x6666
    call rax
    xor rbx, 0x1111
    xor rbp, 0x2222
    xor r12, 0x3333
    xor r13, 0x4444
    xor r14, 0x5555
    xor r15, 0x6666
    or rbx, rbp
    or rbx, r12
    or rbx, r13
    or rbx, r14
    or rbx, r15
    pop rdx
    xor ecx, ecx
    test rbx, rbx
    sete cl
    mov [rdx], rcx
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    ret
.att_syntax
)");

namespace
{
    enum Kind { Add, Sub, AddSame, SubSame, Mul, AddMul, SubMul };
    struct Kernel
    {
        const char *name;
        Kind kind;
        void *code;
    };
    const Kernel kernels[] = {
        {"add_n", Add, (void *)code_add_n},           {"sub_n", Sub, (void *)code_sub_n},
        {"add_same", AddSame, (void *)code_add_same}, {"sub_same", SubSame, (void *)code_sub_same},
        {"mul_1", Mul, (void *)code_mul_1},           {"addmul_1", AddMul, (void *)code_addmul_1},
        {"submul_1", SubMul, (void *)code_submul_1},
    };

    std::uint64_t state = 1;
    Word Next()
    {
        Word z = (state += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }
    // Often all ones or zero, since those make the long carries.
    Word Limb(int style)
    {
        const Word pick = Next();
        if (style == 0) return pick;
        if (style == 1) return ~0ull;
        if (style == 2) return pick % 3 == 0 ? pick : pick % 3 == 1 ? ~0ull : 0;
        return pick % 2 ? ~0ull : ~0ull - 1;
    }

    Word Plain(Kind kind, Word *r, const Word *a, const Word *b, std::size_t n, Word m)
    {
        Word carry = 0;
        for (std::size_t i = 0; i < n; ++i)
        {
            Long t;
            switch (kind)
            {
            case Add: t = Long(a[i]) + b[i] + carry; r[i] = Word(t); carry = Word(t >> 64); break;
            case AddSame: t = Long(r[i]) + a[i] + carry; r[i] = Word(t); carry = Word(t >> 64); break;
            case Sub: t = Long(a[i]) - b[i] - carry; r[i] = Word(t); carry = Word(t >> 64) & 1; break;
            case SubSame: t = Long(r[i]) - a[i] - carry; r[i] = Word(t); carry = Word(t >> 64) & 1; break;
            case Mul: t = Long(a[i]) * m + carry; r[i] = Word(t); carry = Word(t >> 64); break;
            case AddMul: t = Long(a[i]) * m + carry + r[i]; r[i] = Word(t); carry = Word(t >> 64); break;
            case SubMul:
                t = Long(a[i]) * m + carry;
                carry = Word(t >> 64) + (r[i] < Word(t));
                r[i] -= Word(t);
                break;
            }
        }
        return carry;
    }

    Word Code(Kind kind, Word *r, const Word *a, const Word *b, std::size_t n, Word m)
    {
        switch (kind)
        {
        case Add: return code_add_n(r, n, a, n, b, n);
        case Sub: return code_sub_n(r, n, a, n, b, n);
        case AddSame: return code_add_same(r, n, a, n);
        case SubSame: return code_sub_same(r, n, a, n);
        case Mul: return code_mul_1(r, n, a, n, m);
        case AddMul: return code_addmul_1(r, n, a, n, m);
        default: return code_submul_1(r, n, a, n, m);
        }
    }

    Word Cpp(Kind kind, Word *r, const Word *a, const Word *b, std::size_t n, Word m)
    {
        namespace K = BigMath::LimbKernel;
        const auto size = static_cast<BigMath::SizeT>(n);
        switch (kind)
        {
        case Add: return K::AddN(r, a, b, size);
        case Sub: return K::SubN(r, a, b, size);
        case AddSame: return K::AddN(r, r, a, size);
        case SubSame: return K::SubN(r, r, a, size);
        case Mul: return K::Mul1(r, a, size, m);
        case AddMul: return K::AddMul1(r, a, size, m);
        default: return K::SubMul1(r, a, size, m);
        }
    }

    Word Gmp(Kind kind, Word *r_, const Word *a_, const Word *b_, std::size_t n, Word m)
    {
        auto r = reinterpret_cast<mp_limb_t *>(r_);
        auto a = reinterpret_cast<const mp_limb_t *>(a_), b = reinterpret_cast<const mp_limb_t *>(b_);
        switch (kind)
        {
        case Add: return mpn_add_n(r, a, b, n);
        case Sub: return mpn_sub_n(r, a, b, n);
        case AddSame: return mpn_add_n(r, r, a, n);
        case SubSame: return mpn_sub_n(r, r, a, n);
        case Mul: return mpn_mul_1(r, a, n, m);
        case AddMul: return mpn_addmul_1(r, a, n, m);
        default: return mpn_submul_1(r, a, n, m);
        }
    }

    bool Test(const Kernel &kernel, std::size_t n, int style)
    {
        constexpr std::size_t margin = 4;
        std::vector<Word> r(n + 2 * margin), a(n + 1), b(n + 1);
        for (Word &limb : r) limb = Limb(style);
        for (Word &limb : a) limb = Limb(style);
        for (Word &limb : b) limb = Limb(style);
        const Word m = Limb(style);
        const std::vector<Word> kept_a = a, kept_b = b;
        std::vector<Word> wanted = r;
        const Word carry = Plain(kernel.kind, wanted.data() + margin, a.data(), b.data(), n, m);

        Word arguments[6] = {Word(r.data() + margin), n, Word(a.data()), n, 0, 0}, kept = 0;
        if (kernel.kind == Add || kernel.kind == Sub) arguments[4] = Word(b.data()), arguments[5] = n;
        else if (kernel.kind >= Mul) arguments[4] = m;
        const Word found = call_checked(kernel.code, arguments, &kept);
        if (found == carry && r == wanted && a == kept_a && b == kept_b && kept == 1) return true;
        std::printf("WRONG: %s, %zu limbs, style %d\n", kernel.name, n, style);
        return false;
    }

    volatile Word sink;

    template <typename F> double Time(F work)
    {
        using Clock = std::chrono::steady_clock;
        std::size_t count = 64;
        double best = 1e99;
        for (int round = 0; round < 12;)
        {
            const auto start = Clock::now();
            for (std::size_t i = 0; i < count; ++i) sink = work();
            const double took = std::chrono::duration<double, std::nano>(Clock::now() - start).count();
            if (took < 1e6) { count *= 2; continue; }
            best = std::min(best, took / count);
            ++round;
        }
        return best;
    }
}

int main()
{
    std::size_t tests = 0, wrong = 0;
    for (const Kernel &kernel : kernels)
        for (std::size_t n = 0; n <= 260; ++n)
            for (int round = 0; round < 80; ++round, ++tests) wrong += !Test(kernel, n, round % 4);
    std::printf("machine code of limbs/specs/Code.antt: %zu tests, %zu wrong\n\n", tests, wrong);
    if (wrong) return 1;

    std::printf("Nanoseconds for one call, the best of 12 runs. A ratio above 1 is slower.\n\n");
    std::printf("%-10s %6s %9s %9s %9s %9s %11s %11s\n", "kernel", "limbs", "code", "loop", "C++", "GMP", "code / C++", "code / GMP");
    for (const Kernel &kernel : kernels)
        for (std::size_t n : {1, 4, 7, 16, 64, 256, 1024})
        {
            std::vector<Word> r(n), a(n), b(n);
            for (std::size_t i = 0; i < n; ++i) r[i] = Next(), a[i] = Next(), b[i] = Next();
            const Word m = Next();
            const auto with = [&](auto function) {
                return Time([&] { return function(kernel.kind, r.data(), a.data(), b.data(), n, m); });
            };
            const double code = with(Code), loop = with(Plain), cpp = with(Cpp), gmp = with(Gmp);
            std::printf("%-10s %6zu %9.2f %9.2f %9.2f %9.2f %11.2f %11.2f\n", kernel.name, n, code, loop, cpp, gmp, code / cpp, code / gmp);
        }
    return 0;
}
