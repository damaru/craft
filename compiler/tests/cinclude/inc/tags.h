/* tags.h - cinclude translator fixture (M2f f34).

   struct/union tags become struct_X / union_X (Q74); a complete aggregate
   whose members all map is a transparent foreign aggregate with fields; a
   pointer to an incomplete tag is still usable. */

#ifndef SC_CINC_TAGS_H
#define SC_CINC_TAGS_H

struct Point {
    int x;
    int y;
};
typedef struct Point Point;
typedef struct Point *PointPtr;

union Value {
    int i;
    float f;
};

struct Nested {
    struct Point origin;
    struct Point corners[2];           /* an array member maps to [2]struct_Point */
};

enum Color {
    COLOR_RED,
    COLOR_GREEN = 3,
    COLOR_BLUE
};
typedef enum Color Color;

struct Rect {
    enum Color c;
    unsigned short w, h;
};

struct Fwd;                            /* incomplete here (opaque) */
struct UsesFwd {
    struct Fwd *p;                     /* a pointer to the opaque tag */
};

#endif
