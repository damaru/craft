#ifndef SC_SIR_INTRIN_H
#define SC_SIR_INTRIN_H

#include <stdint.h>

typedef enum { IF_DIVERGES = 1, IF_UNSAFE = 2, IF_SCOPE_ENTER = 4, IF_SCOPE_ARG = 8, IF_CAPTURES = 16,
               IF_BARRIER = 32, IF_MAY_BLOCK = 64, IF_FREES = 128, IF_ALLOCS = 256 } IntrinFlag;
typedef enum {
#define IN(n, id, f) id,
#include "intrin.def"
#undef IN
    IN_COUNT } IntrinId;
/* rows: IN_FREE IN_DROP IN_SWAP IN_REPLACE IN_TAKE IN_BOX IN_BOX_ZEROED IN_TRAP IN_UNREACHABLE IN_LONGJMP IN_SETJMP
         IN_RAW_PTR IN_GC_* IN_VOLATILE_* IN_GET_UNCHECKED*
         IN_SCOPE_ENTER (IF_SCOPE_ENTER)          IN_SCOPE_BARRIER (IF_SCOPE_ARG|IF_BARRIER|IF_MAY_BLOCK)
         IN_SCOPE_TAKE_ERR (IF_SCOPE_ARG)         IN_TASK_START (IF_SCOPE_ARG|IF_CAPTURES)
         IN_TASK_JOIN (IF_MAY_BLOCK)              IN_TASK_CANCEL ()
         IN_CHECKPOINT (IF_MAY_BLOCK)             IN_SLEEP (IF_MAY_BLOCK)
         IN_SELECT (IF_SCOPE_ARG|IF_MAY_BLOCK)    (M9's select)
         IN_ASM (IF_UNSAFE)                       (M6's asm statement; operands are uses)
         IN_VEC_METHOD ()                         (M3's built-in vec/mask methods; operand 0 is M3's method id, Q202)
         IN_VEC_LOAD_UNCHECKED (IF_UNSAFE)        IN_VEC_STORE_UNCHECKED (IF_UNSAFE) */
uint32_t    intrin_flags(IntrinId);
const char *intrin_name(IntrinId);
IntrinId    intrin_by_name(const char *unit_qualified_name);   /* the prelude/std names M2 and M9 resolve to; IN_COUNT if none.
                                                                  Maps the prelude Task.join -> IN_TASK_JOIN, Task.cancel -> IN_TASK_CANCEL,
                                                                  sleep -> IN_SLEEP, checkpoint -> IN_CHECKPOINT (declared by M4's prelude). */

#endif /* SC_SIR_INTRIN_H */
