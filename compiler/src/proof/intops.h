#ifndef SC_PROOF_INTOPS_H
#define SC_PROOF_INTOPS_H

#include "base.h"
#include "core.h"

/* Pure integer semantics of spec/language.md §4.1 and §7.1:
 * two's-complement wrap-around on arithmetic, explicit traps on div/rem by 0,
 * signed MIN / -1 (and MIN % -1), and out-of-range shifts.
 * Shared by the symbolic normaliser and the concrete test evaluator. */

typedef enum IoTrap {
    IO_OK = 0,
    IO_TRAP_DIV0,
    IO_TRAP_OVERFLOW, /* signed MIN / -1 or MIN % -1 */
    IO_TRAP_SHIFT,    /* shift count >= bit width */
    IO_TRAP_CAST      /* invalid enum/char cast */
} IoTrap;

uint64_t io_mask(unsigned bits);
uint64_t io_wrap(uint64_t v, unsigned bits, bool sgn);
int64_t  io_sext(uint64_t v, unsigned bits);
IoTrap   io_un(COp op, unsigned bits, bool sgn, uint64_t a, uint64_t *out);
IoTrap   io_bin(COp op, unsigned bits, bool sgn, uint64_t a, uint64_t b, uint64_t *out);
IoTrap   io_cast(unsigned from_bits, bool from_sgn,
                 unsigned to_bits, bool to_sgn,
                 uint64_t a, uint64_t *out);
int      io_cmp(unsigned bits, bool sgn, uint64_t a, uint64_t b);
const char *io_trap_text(IoTrap t);

#endif
