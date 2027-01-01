// The Intel compiler's run time libraries (libirc, libimf), for a dump without
// them: the functions SEGA Race TV calls. Those of libimf named __libm_sse2_*
// take and return their values in XMM registers; the other registers are kept.
#include <math.h>
#include <string.h>

#define INTEL_STR2(x) #x
#define INTEL_STR(x) INTEL_STR2(x)
#define INTEL_SYM(name) INTEL_STR(__USER_LABEL_PREFIX__) #name

#define INTEL_ENTER                                                                                                              \
    ".intel_syntax noprefix\n\t"                                                                                                 \
    "push ebp\n\tmov ebp, esp\n\tpush eax\n\tpush ecx\n\tpush edx\n\tsub esp, 128\n\tand esp, -16\n\t"                             \
    "movups [esp + 32], xmm2\n\tmovups [esp + 48], xmm3\n\tmovups [esp + 64], xmm4\n\t"                                           \
    "movups [esp + 80], xmm5\n\tmovups [esp + 96], xmm6\n\tmovups [esp + 112], xmm7\n\t"
#define INTEL_LEAVE                                                                                                              \
    "movups xmm2, [esp + 32]\n\tmovups xmm3, [esp + 48]\n\tmovups xmm4, [esp + 64]\n\t"                                           \
    "movups xmm5, [esp + 80]\n\tmovups xmm6, [esp + 96]\n\tmovups xmm7, [esp + 112]\n\t"                                          \
    "lea esp, [ebp - 12]\n\tpop edx\n\tpop ecx\n\tpop eax\n\tpop ebp\n\tret\n\t"                                                   \
    ".att_syntax prefix\n\t"

// One value in XMM0 (atan2's second in XMM1), the result in XMM0.
#define INTEL_DOUBLE(name, expr)                                                                                                 \
    extern "C" __attribute__((used)) double intelC_##name(double x, double y)                                                    \
    {                                                                                                                            \
        (void)y;                                                                                                                 \
        return expr;                                                                                                             \
    }                                                                                                                            \
    extern "C" void __attribute__((naked)) intelSse2_##name()                                                                    \
    {                                                                                                                            \
        __asm__(INTEL_ENTER "movsd [esp], xmm0\n\tmovsd [esp + 8], xmm1\n\tcall " INTEL_SYM(intelC_##name)                       \
                "\n\tfstp qword ptr [esp]\n\tmovsd xmm0, [esp]\n\t" INTEL_LEAVE);                                                \
    }
#define INTEL_FLOAT(name, expr)                                                                                                  \
    extern "C" __attribute__((used)) float intelC_##name(float x)                                                                \
    {                                                                                                                            \
        return expr;                                                                                                             \
    }                                                                                                                            \
    extern "C" void __attribute__((naked)) intelSse2_##name()                                                                    \
    {                                                                                                                            \
        __asm__(INTEL_ENTER "movss [esp], xmm0\n\tcall " INTEL_SYM(intelC_##name)                                                \
                "\n\tfstp dword ptr [esp]\n\tmovss xmm0, [esp]\n\t" INTEL_LEAVE);                                                \
    }

INTEL_DOUBLE(sin, ::sin(x))
INTEL_DOUBLE(acos, ::acos(x))
INTEL_DOUBLE(atan, ::atan(x))
INTEL_DOUBLE(atan2, ::atan2(x, y))
INTEL_FLOAT(sinf, ::sinf(x))
INTEL_FLOAT(cosf, ::cosf(x))
INTEL_FLOAT(tanf, ::tanf(x))
INTEL_FLOAT(acosf, ::acosf(x))
INTEL_FLOAT(asinf, ::asinf(x))
INTEL_FLOAT(atanf, ::atanf(x))
INTEL_FLOAT(logf, ::logf(x))
INTEL_FLOAT(log10f, ::log10f(x))

// The sine in XMM0, the cosine in XMM1.
extern "C" __attribute__((used)) void intelC_sincos(double x, double *out)
{
    out[0] = ::sin(x);
    out[1] = ::cos(x);
}
extern "C" __attribute__((used)) void intelC_sincosf(float x, float *out)
{
    out[0] = ::sinf(x);
    out[1] = ::cosf(x);
}
extern "C" void __attribute__((naked)) intelSse2_sincos()
{
    __asm__(INTEL_ENTER "movsd [esp], xmm0\n\tlea eax, [esp + 16]\n\tmov [esp + 8], eax\n\tcall " INTEL_SYM(
        intelC_sincos) "\n\tmovsd xmm0, [esp + 16]\n\tmovsd xmm1, [esp + 24]\n\t" INTEL_LEAVE);
}
extern "C" void __attribute__((naked)) intelSse2_sincosf()
{
    __asm__(INTEL_ENTER "movss [esp], xmm0\n\tlea eax, [esp + 16]\n\tmov [esp + 4], eax\n\tcall " INTEL_SYM(
        intelC_sincosf) "\n\tmovss xmm0, [esp + 16]\n\tmovss xmm1, [esp + 20]\n\t" INTEL_LEAVE);
}

static void *intelMemcpy(void *dst, const void *src, size_t n)
{
    return memcpy(dst, src, n);
}
static void *intelMemset(void *dst, int value, size_t n)
{
    return memset(dst, value, n);
}
static int intelMemcmp(const void *a, const void *b, size_t n)
{
    return memcmp(a, b, n);
}
static void *intelMemzero(void *dst, size_t n)
{
    return memset(dst, 0, n);
}
static void intelProcInit()
{
}

#define INTEL_FUNCTIONS(F)                                                                                                       \
    F("_intel_fast_memcpy", intelMemcpy)                                                                                         \
    F("_intel_fast_memset", intelMemset)                                                                                         \
    F("_intel_fast_memcmp", intelMemcmp)                                                                                         \
    F("__intel_VEC_memcpy", intelMemcpy)                                                                                         \
    F("__intel_VEC_memzero", intelMemzero)                                                                                       \
    F("__intel_new_proc_init_P", intelProcInit)                                                                                  \
    F("__libm_sse2_sin", intelSse2_sin)                                                                                          \
    F("__libm_sse2_acos", intelSse2_acos)                                                                                        \
    F("__libm_sse2_atan", intelSse2_atan)                                                                                        \
    F("__libm_sse2_atan2", intelSse2_atan2)                                                                                      \
    F("__libm_sse2_sinf", intelSse2_sinf)                                                                                        \
    F("__libm_sse2_cosf", intelSse2_cosf)                                                                                        \
    F("__libm_sse2_tanf", intelSse2_tanf)                                                                                        \
    F("__libm_sse2_acosf", intelSse2_acosf)                                                                                      \
    F("__libm_sse2_asinf", intelSse2_asinf)                                                                                      \
    F("__libm_sse2_atanf", intelSse2_atanf)                                                                                      \
    F("__libm_sse2_logf", intelSse2_logf)                                                                                        \
    F("__libm_sse2_log10f", intelSse2_log10f)                                                                                    \
    F("__libm_sse2_sincos", intelSse2_sincos)                                                                                    \
    F("__libm_sse2_sincosf", intelSse2_sincosf)
