#ifndef CPU_H
#define CPU_H
/* The only inline assembly allowed: small helpers the original provably had, because
   VC7.1 cannot generate these instruction sequences from C or intrinsics. */

/* flush the CPU caches */
#define __wbinvd() __asm wbinvd

/* num / sqrt(x), approximate. 334 inlined copies in the game, always rsqrtss / mulss / movss. */
static __forceinline float divSqrt(float num, float x)
{
    float r;
    __asm rsqrtss xmm0, x
    __asm mulss xmm0, num
    __asm movss r, xmm0
    return r;
}

/* unaligned copy of a 4x4 matrix */
static __forceinline void asmMatCopy(float *dst, float *src)
{
    __asm {
        mov esi, src
        mov edi, dst
        movups xmm0, [esi + 0]
        movups xmm1, [esi + 16]
        movups xmm2, [esi + 32]
        movups xmm3, [esi + 48]
        movups [edi + 0], xmm0
        movups [edi + 16], xmm1
        movups [edi + 32], xmm2
        movups [edi + 48], xmm3
    }
}

/* dst = constant matrix, src is a 16-byte aligned global */
#define asmMatSet(dst, src) \
    __asm lea esi, src \
    __asm mov edi, dst \
    __asm movaps xmm0, [esi + 0] \
    __asm movaps xmm1, [esi + 16] \
    __asm movaps xmm2, [esi + 32] \
    __asm movaps xmm3, [esi + 48] \
    __asm movups [edi + 0], xmm0 \
    __asm movups [edi + 16], xmm1 \
    __asm movups [edi + 32], xmm2 \
    __asm movups [edi + 48], xmm3

/* count copies of the matrix at src; one use per function (it has a label) */
#define asmMatFill(dst, src, count) \
    __asm mov esi, src \
    __asm mov edi, dst \
    __asm mov ecx, count \
    __asm movups xmm0, [esi + 0] \
    __asm movups xmm1, [esi + 16] \
    __asm movups xmm2, [esi + 32] \
    __asm movups xmm3, [esi + 48] \
    __asm next: \
    __asm movups [edi + 0], xmm0 \
    __asm movups [edi + 16], xmm1 \
    __asm movups [edi + 32], xmm2 \
    __asm movups [edi + 48], xmm3 \
    __asm add edi, 64 \
    __asm dec ecx \
    __asm jnz next

/* the same from an aligned global */
#define asmMatSetArray(dst, src, count) \
    __asm lea esi, src \
    __asm mov edi, dst \
    __asm mov ecx, count \
    __asm movaps xmm0, [esi + 0] \
    __asm movaps xmm1, [esi + 16] \
    __asm movaps xmm2, [esi + 32] \
    __asm movaps xmm3, [esi + 48] \
    __asm next: \
    __asm movups [edi + 0], xmm0 \
    __asm movups [edi + 16], xmm1 \
    __asm movups [edi + 32], xmm2 \
    __asm movups [edi + 48], xmm3 \
    __asm add edi, 64 \
    __asm dec ecx \
    __asm jnz next

/* dst = transpose(src) */
static __forceinline void asmMatTranspose(float *dst, float *src)
{
    __asm {
        mov esi, src
        mov edi, dst
        movups xmm0, [esi + 0]
        movups xmm1, [esi + 16]
        movups xmm2, [esi + 32]
        movups xmm3, [esi + 48]
        movss [edi + 0], xmm0
        movss [edi + 4], xmm1
        movss [edi + 8], xmm2
        movss [edi + 12], xmm3
        movaps xmm4, xmm0
        movaps xmm5, xmm1
        movaps xmm6, xmm2
        movaps xmm7, xmm3
        shufps xmm0, xmm0, 0x0D
        shufps xmm1, xmm1, 0x0D
        shufps xmm2, xmm2, 0x0D
        shufps xmm3, xmm3, 0x0D
        shufps xmm4, xmm4, 2
        shufps xmm5, xmm5, 2
        shufps xmm6, xmm6, 2
        shufps xmm7, xmm7, 2
        movss [edi + 16], xmm0
        movss [edi + 20], xmm1
        movss [edi + 24], xmm2
        movss [edi + 28], xmm3
        movss [edi + 32], xmm4
        movss [edi + 36], xmm5
        movss [edi + 40], xmm6
        movss [edi + 44], xmm7
        shufps xmm0, xmm0, 1
        shufps xmm1, xmm1, 1
        shufps xmm2, xmm2, 1
        shufps xmm3, xmm3, 1
        movss [edi + 48], xmm0
        movss [edi + 52], xmm1
        movss [edi + 56], xmm2
        movss [edi + 60], xmm3
    }
}

/* dst = a * b; dst must not overlap a or b */
static __forceinline void asmMatMul(float *dst, float *a, float *b)
{
    __asm {
        mov edx, a
        mov eax, dst
        mov ecx, b
        movss xmm0, [edx]
        movups xmm1, [ecx]
        shufps xmm0, xmm0, 0
        movss xmm2, [edx + 4]
        mulps xmm0, xmm1
        shufps xmm2, xmm2, 0
        movups xmm3, [ecx + 16]
        movss xmm7, [edx + 8]
        mulps xmm2, xmm3
        shufps xmm7, xmm7, 0
        addps xmm0, xmm2
        movups xmm4, [ecx + 32]
        movss xmm2, [edx + 12]
        mulps xmm7, xmm4
        shufps xmm2, xmm2, 0
        addps xmm0, xmm7
        movups xmm5, [ecx + 48]
        movss xmm6, [edx + 16]
        mulps xmm2, xmm5
        movss xmm7, [edx + 20]
        shufps xmm6, xmm6, 0
        addps xmm0, xmm2
        shufps xmm7, xmm7, 0
        movlps [eax], xmm0
        movhps [eax + 8], xmm0
        mulps xmm7, xmm3
        movss xmm0, [edx + 24]
        mulps xmm6, xmm1
        shufps xmm0, xmm0, 0
        addps xmm6, xmm7
        mulps xmm0, xmm4
        movss xmm2, [edx + 36]
        addps xmm6, xmm0
        movss xmm0, [edx + 28]
        movss xmm7, [edx + 32]
        shufps xmm0, xmm0, 0
        shufps xmm7, xmm7, 0
        mulps xmm0, xmm5
        mulps xmm7, xmm1
        addps xmm6, xmm0
        shufps xmm2, xmm2, 0
        movlps [eax + 16], xmm6
        movhps [eax + 24], xmm6
        mulps xmm2, xmm3
        movss xmm6, [edx + 40]
        addps xmm7, xmm2
        shufps xmm6, xmm6, 0
        movss xmm2, [edx + 44]
        mulps xmm6, xmm4
        shufps xmm2, xmm2, 0
        addps xmm7, xmm6
        mulps xmm2, xmm5
        movss xmm0, [edx + 52]
        addps xmm7, xmm2
        shufps xmm0, xmm0, 0
        movlps [eax + 32], xmm7
        movss xmm2, [edx + 48]
        movhps [eax + 40], xmm7
        mulps xmm0, xmm3
        shufps xmm2, xmm2, 0
        movss xmm6, [edx + 56]
        mulps xmm2, xmm1
        shufps xmm6, xmm6, 0
        addps xmm2, xmm0
        mulps xmm6, xmm4
        movss xmm7, [edx + 60]
        shufps xmm7, xmm7, 0
        addps xmm2, xmm6
        mulps xmm7, xmm5
        addps xmm2, xmm7
        movups [eax + 48], xmm2
    }
}

/* low half of the time stamp counter */
static __forceinline unsigned int asmCycles(void)
{
    unsigned int t;
    __asm rdtsc
    __asm mov t, eax
    return t;
}
#endif
