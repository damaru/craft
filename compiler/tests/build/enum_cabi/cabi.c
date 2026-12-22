/* C side of the Q200 enum C-ABI boundary (tests/build/enum_cabi/enum.craft).
   Declares the same underlying types, discriminants and payload-enum layout
   and calls across the boundary in both directions. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef uint8_t Mode;
typedef uint16_t Op;
typedef int16_t Signed;
typedef int CInt;
typedef struct { int16_t f0; uint8_t f1; } MsgEmpty;
typedef struct {
    uint16_t tag;
    union {
        uint8_t Pong;
        MsgEmpty Empty;
    } payload;
} Msg;

extern Mode scabi_mode(Mode m);
extern uint8_t scabi_mode_value(Mode m);
extern Op scabi_op(Op o);
extern uint16_t scabi_msg_tag(Msg m);
extern int32_t scabi_msg_pong_value(uint8_t x);
extern int32_t scabi_msg_empty_sum(Msg m);
extern uint32_t scabi_sizes(void);

/* C -> Craft functions called from the Craft side through its extern "C"
   block; the prototypes there must match these definitions. */
Mode cabi_mode_roundtrip(Mode m) { return m; }
Op cabi_op_roundtrip(Op o) { return o; }
Signed cabi_signed_roundtrip(Signed s) { return s; }
CInt cabi_cint_roundtrip(CInt c) { return c; }
Msg cabi_msg_pong(Msg m) { return m; }
Msg cabi_msg_values(void) { Msg m; memset(&m, 0, sizeof m); m.tag = 0x100; return m; }
int32_t cabi_msg_empty(Msg m) { return (int32_t)m.payload.Empty.f0 * 100 + m.payload.Empty.f1; }
int cabi_check_size(uint32_t tag, size_t sz) {
    return sz == (tag == 1 ? 1 : tag == 2 ? 2 : tag == 3 ? 2 : tag == 4 ? 4 : 6);
}

int main(void) {
    int fails = 0;
    if (sizeof(Mode) != 1 || sizeof(Op) != 2 || sizeof(Signed) != 2 ||
        sizeof(CInt) != 4 || sizeof(Msg) != 6) {
        printf("FAIL C sizes\n");
        fails++;
    }
    if (scabi_sizes() != 31) { printf("FAIL Craft sizes: %u\n", scabi_sizes()); fails++; }
    if (scabi_mode_value((Mode)3) != 3) { printf("FAIL Mode.Wake\n"); fails++; }
    if (scabi_mode((Mode)1) != 1) { printf("FAIL Mode roundtrip\n"); fails++; }
    if (scabi_op((Op)0xFF) != 0xFF || scabi_op((Op)0x11) != 0x11) { printf("FAIL Op roundtrip\n"); fails++; }
    if (scabi_mode_value(3) != 3) { printf("FAIL C->Craft Mode value\n"); fails++; }
    {
        Msg m; memset(&m, 0, sizeof m);
        m.tag = 1; m.payload.Pong = 9;
        if (scabi_msg_tag(m) != 1) { printf("FAIL Msg.Pong tag\n"); fails++; }
        m = cabi_msg_pong(m);
        if (m.tag != 1 || m.payload.Pong != 9) { printf("FAIL Msg.Pong roundtrip\n"); fails++; }
        if (scabi_msg_pong_value(9) != 9) { printf("FAIL Craft Msg.Pong value\n"); fails++; }
    }
    if (scabi_msg_tag(cabi_msg_values()) != 2) { printf("FAIL Msg.Data tag\n"); fails++; }
    {
        Msg m; memset(&m, 0, sizeof m);
        m.tag = 0x101; m.payload.Empty.f0 = -2; m.payload.Empty.f1 = 7;
        if (scabi_msg_tag(m) != 3) { printf("FAIL Msg.Empty tag\n"); fails++; }
        if (scabi_msg_empty_sum(m) != -193) { printf("FAIL Craft Msg.Empty sum\n"); fails++; }
        if (cabi_msg_empty(m) != -193) { printf("FAIL C Msg.Empty sum\n"); fails++; }
    }
    if (!cabi_check_size(5, sizeof(Msg))) { printf("FAIL Msg size callback\n"); fails++; }
    if (fails == 0) { printf("enum_cabi ok\n"); return 0; }
    return 1;
}
