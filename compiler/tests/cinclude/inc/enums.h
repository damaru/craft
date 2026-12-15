/* enums.h - cinclude translator fixture (M2f f34).

   A C enum maps to its compatible integer type (enum_X is an alias of
   c_int/c_uint) and its enumerators become consts (Q67, Q74). */

#ifndef SC_CINC_ENUMS_H
#define SC_CINC_ENUMS_H

enum Dir {
    DIR_NONE = 0,
    DIR_UP = 1,
    DIR_DOWN = -1
};
typedef enum Dir Dir;

enum Bitset {
    BS_A = 1,
    BS_B = 2,
    BS_C = 4,
    BS_ALL = BS_A | BS_B | BS_C
};

enum Big {
    BIG_MIN = -2147483647 - 1,
    BIG_MAX = 2147483647
};

enum {                                 /* anonymous enum: its enumerators only */
    ANON_A = 10,
    ANON_B = 11
};

typedef enum {                         /* a typedef of an anonymous enum */
    FLAG_OFF = 5,
    FLAG_ON = 6
} Flag;

#endif
