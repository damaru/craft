#include "intops.h"

/* Pure integer semantics of spec/language.md §4.1 and §7.1.
 * All intermediate arithmetic uses unsigned uint64_t to avoid C UB. */

uint64_t io_mask(unsigned bits) {
    if (bits == 0)
        return 0;
    if (bits >= 64)
        return ~UINT64_C(0);
    return (UINT64_C(1) << bits) - 1;
}

uint64_t io_wrap(uint64_t v, unsigned bits, bool sgn) {
    (void)sgn;
    return v & io_mask(bits);
}

int64_t io_sext(uint64_t v, unsigned bits) {
    uint64_t m = io_mask(bits);
    uint64_t x = v & m;

    if (bits == 0)
        return 0;
    if (bits < 64) {
        uint64_t sign_bit = UINT64_C(1) << (bits - 1);
        if (x & sign_bit)
            x |= ~m;
    }
    return (int64_t)x;
}

static uint64_t signed_min_bits(unsigned bits) {
    if (bits == 0)
        return 0;
    return UINT64_C(1) << (bits - 1);
}

IoTrap io_un(COp op, unsigned bits, bool sgn, uint64_t a, uint64_t *out) {
    uint64_t m = io_mask(bits);
    uint64_t x = a & m;

    (void)sgn;
    switch (op) {
    case OP_NEG:
        *out = (UINT64_C(0) - x) & m;
        return IO_OK;
    case OP_BNOT:
        *out = (~x) & m;
        return IO_OK;
    case OP_NOT:
        *out = (x == 0) ? 1 : 0;
        return IO_OK;
    default:
        *out = 0;
        return IO_TRAP_CAST;
    }
}

IoTrap io_bin(COp op, unsigned bits, bool sgn, uint64_t a, uint64_t b, uint64_t *out) {
    uint64_t m = io_mask(bits);
    uint64_t ua = a & m;
    uint64_t ub = b & m;

    switch (op) {
    case OP_ADD:
        *out = (ua + ub) & m;
        return IO_OK;
    case OP_SUB:
        *out = (ua - ub) & m;
        return IO_OK;
    case OP_MUL:
        *out = (ua * ub) & m;
        return IO_OK;
    case OP_DIV:
        if (ub == 0)
            return IO_TRAP_DIV0;
        if (!sgn) {
            *out = (ua / ub) & m;
            return IO_OK;
        } else {
            int64_t sa = io_sext(ua, bits);
            int64_t sb = io_sext(ub, bits);
            if (ua == signed_min_bits(bits) && sb == -1)
                return IO_TRAP_OVERFLOW;
            *out = ((uint64_t)(sa / sb)) & m;
            return IO_OK;
        }
    case OP_REM:
        if (ub == 0)
            return IO_TRAP_DIV0;
        if (!sgn) {
            *out = (ua % ub) & m;
            return IO_OK;
        } else {
            int64_t sa = io_sext(ua, bits);
            int64_t sb = io_sext(ub, bits);
            if (ua == signed_min_bits(bits) && sb == -1)
                return IO_TRAP_OVERFLOW;
            *out = ((uint64_t)(sa % sb)) & m;
            return IO_OK;
        }
    case OP_SHL:
        if (b >= (uint64_t)bits)
            return IO_TRAP_SHIFT;
        *out = (ua << (unsigned)b) & m;
        return IO_OK;
    case OP_SHR:
        if (b >= (uint64_t)bits)
            return IO_TRAP_SHIFT;
        if (!sgn) {
            *out = (ua >> (unsigned)b) & m;
        } else {
            /* Arithmetic right shift implemented via unsigned ops (no C UB). */
            unsigned sh = (unsigned)b;
            uint64_t sign_bit = UINT64_C(1) << (bits - 1);
            uint64_t res = ua >> sh;
            if ((ua & sign_bit) && sh > 0) {
                uint64_t fill = m ^ (m >> sh);
                res |= fill;
            }
            *out = res & m;
        }
        return IO_OK;
    case OP_BAND:
        *out = (ua & ub) & m;
        return IO_OK;
    case OP_BOR:
        *out = (ua | ub) & m;
        return IO_OK;
    case OP_BXOR:
        *out = (ua ^ ub) & m;
        return IO_OK;
    case OP_EQ:
        *out = (ua == ub) ? 1 : 0;
        return IO_OK;
    case OP_NE:
        *out = (ua != ub) ? 1 : 0;
        return IO_OK;
    case OP_LT:
        *out = (io_cmp(bits, sgn, ua, ub) < 0) ? 1 : 0;
        return IO_OK;
    case OP_LE:
        *out = (io_cmp(bits, sgn, ua, ub) <= 0) ? 1 : 0;
        return IO_OK;
    case OP_GT:
        *out = (io_cmp(bits, sgn, ua, ub) > 0) ? 1 : 0;
        return IO_OK;
    case OP_GE:
        *out = (io_cmp(bits, sgn, ua, ub) >= 0) ? 1 : 0;
        return IO_OK;
    case OP_LAND:
        *out = (ua != 0 && ub != 0) ? 1 : 0;
        return IO_OK;
    case OP_LOR:
        *out = (ua != 0 || ub != 0) ? 1 : 0;
        return IO_OK;
    default:
        *out = 0;
        return IO_TRAP_CAST;
    }
}

IoTrap io_cast(unsigned from_bits, bool from_sgn,
               unsigned to_bits, bool to_sgn,
               uint64_t a, uint64_t *out) {
    uint64_t v = a & io_mask(from_bits);

    (void)to_sgn;
    if (from_sgn && to_bits > from_bits)
        v = (uint64_t)io_sext(v, from_bits);
    *out = v & io_mask(to_bits);
    return IO_OK;
}

int io_cmp(unsigned bits, bool sgn, uint64_t a, uint64_t b) {
    uint64_t m = io_mask(bits);
    uint64_t ua = a & m;
    uint64_t ub = b & m;

    if (!sgn)
        return (ua < ub) ? -1 : (ua > ub) ? 1 : 0;
    {
        int64_t sa = io_sext(ua, bits);
        int64_t sb = io_sext(ub, bits);
        return (sa < sb) ? -1 : (sa > sb) ? 1 : 0;
    }
}

const char *io_trap_text(IoTrap t) {
    switch (t) {
    case IO_OK:            return "ok";
    case IO_TRAP_DIV0:     return "division by zero";
    case IO_TRAP_OVERFLOW: return "integer overflow";
    case IO_TRAP_SHIFT:    return "shift count out of range";
    case IO_TRAP_CAST:     return "invalid cast";
    default:               return "trap";
    }
}
