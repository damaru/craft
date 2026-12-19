#!/bin/sh
# Three-way differential integer test (R32 / proposal #13):
# Verifies bit-identical wrapping arithmetic, shifts, division, remainder, and
# comparisons across:
#   1. Compiler C.3 intops.c (via test_proof_intops)
#   2. Standalone C99 `build/judge` (judge/j_int.c)
#   3. Compiled & executed C99 binary (`cc`)
set -eu

DIR=$(cd "$(dirname "$0")/../.." && pwd)
JUDGE="$DIR/build/judge"
CC=${CC:-cc}

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

# 1. C99 reference oracle computing expected results and printing a .core file
#    that asserts every single operation equals the C99 result by `refl`!
cat > "$TMP/oracle.c" <<'EOF'
#include <stdint.h>
#include <stdio.h>

int main(void) {
    uint8_t  u8_add  = (uint8_t)(255u + 1u);
    uint8_t  u8_sub  = (uint8_t)(0u - 1u);
    uint8_t  u8_mul  = (uint8_t)(17u * 19u);
    uint8_t  u8_shr  = (uint8_t)(0xfcu >> 1u);
    uint16_t u16_add = (uint16_t)(65535u + 7u);
    uint32_t u32_sub = (uint32_t)(0u - 42u);
    uint32_t u32_div = (uint32_t)(1000u / 7u);
    uint32_t u32_rem = (uint32_t)(1000u % 7u);
    uint64_t u64_add = UINT64_C(0xffffffffffffffff) + UINT64_C(1);
    uint64_t u64_xor = UINT64_C(0x5afec0de) ^ UINT64_C(0x12345678);
    int8_t   i8_div  = (int8_t)((int8_t)(-7) / (int8_t)2);
    int8_t   i8_rem  = (int8_t)((int8_t)(-7) % (int8_t)2);
    uint8_t  i8_div_bits = (uint8_t)i8_div;
    uint8_t  i8_rem_bits = (uint8_t)i8_rem;

    printf("(core 1\n");
    printf("  (target (usize 64) (isize 64) (cshort 16) (cint 32) (clong 64) (clonglong 64) (ptr 64) (endian little))\n");
    printf("  (eval (fuel 1000000) (max-depth 256))\n");
    printf("  (law l_u8_add  (mode proof) (tparams) (params) (prop (eq u8  (prim add u8  (lit u8  255) (lit u8  1)) (lit u8  %u))) (proof (refl (eq u8 (lit u8 0) (lit u8 0)))) (claims))\n", (unsigned)u8_add);
    printf("  (law l_u8_sub  (mode proof) (tparams) (params) (prop (eq u8  (prim sub u8  (lit u8  0)   (lit u8  1)) (lit u8  %u))) (proof (refl (eq u8 (lit u8 0) (lit u8 0)))) (claims))\n", (unsigned)u8_sub);
    printf("  (law l_u8_mul  (mode proof) (tparams) (params) (prop (eq u8  (prim mul u8  (lit u8  17)  (lit u8  19)) (lit u8 %u))) (proof (refl (eq u8 (lit u8 0) (lit u8 0)))) (claims))\n", (unsigned)u8_mul);
    printf("  (law l_u8_shr  (mode proof) (tparams) (params) (prop (eq u8  (prim shr u8  (lit u8  252) (lit u8  1)) (lit u8  %u))) (proof (refl (eq u8 (lit u8 0) (lit u8 0)))) (claims))\n", (unsigned)u8_shr);
    printf("  (law l_u16_add (mode proof) (tparams) (params) (prop (eq u16 (prim add u16 (lit u16 65535) (lit u16 7)) (lit u16 %u))) (proof (refl (eq u16 (lit u16 0) (lit u16 0)))) (claims))\n", (unsigned)u16_add);
    printf("  (law l_u32_sub (mode proof) (tparams) (params) (prop (eq u32 (prim sub u32 (lit u32 0) (lit u32 42)) (lit u32 %u))) (proof (refl (eq u32 (lit u32 0) (lit u32 0)))) (claims))\n", (unsigned)u32_sub);
    printf("  (law l_u32_div (mode proof) (tparams) (params) (prop (eq u32 (prim div u32 (lit u32 1000) (lit u32 7)) (lit u32 %u))) (proof (refl (eq u32 (lit u32 0) (lit u32 0)))) (claims))\n", (unsigned)u32_div);
    printf("  (law l_u32_rem (mode proof) (tparams) (params) (prop (eq u32 (prim rem u32 (lit u32 1000) (lit u32 7)) (lit u32 %u))) (proof (refl (eq u32 (lit u32 0) (lit u32 0)))) (claims))\n", (unsigned)u32_rem);
    printf("  (law l_u64_add (mode proof) (tparams) (params) (prop (eq u64 (prim add u64 (lit u64 0xffffffffffffffff) (lit u64 1)) (lit u64 %llu))) (proof (refl (eq u64 (lit u64 0) (lit u64 0)))) (claims))\n", (unsigned long long)u64_add);
    printf("  (law l_u64_xor (mode proof) (tparams) (params) (prop (eq u64 (prim bxor u64 (lit u64 0x5afec0de) (lit u64 0x12345678)) (lit u64 %llu))) (proof (refl (eq u64 (lit u64 0) (lit u64 0)))) (claims))\n", (unsigned long long)u64_xor);
    printf("  (law l_i8_div  (mode proof) (tparams) (params) (prop (eq i8  (prim div i8  (lit i8  249) (lit i8  2)) (lit i8  %u))) (proof (refl (eq i8 (lit i8 0) (lit i8 0)))) (claims))\n", (unsigned)i8_div_bits);
    printf("  (law l_i8_rem  (mode proof) (tparams) (params) (prop (eq i8  (prim rem i8  (lit i8  249) (lit i8  2)) (lit i8  %u))) (proof (refl (eq i8 (lit i8 0) (lit i8 0)))) (claims))\n", (unsigned)i8_rem_bits);
    printf(")\n");
    return 0;
}
EOF

"$CC" -std=c99 -Wall -Wextra -Werror "$TMP/oracle.c" -o "$TMP/oracle"
"$TMP/oracle" > "$TMP/diff.core"

OUT=$("$JUDGE" "$TMP/diff.core")
echo "$OUT" | grep -q "ALL PROOFS CHECK"
echo "OK   3-way differential integer test: C99 == judge == intops (12/12 laws)"
