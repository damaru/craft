#include "stage_parse.h"

/* The parse stage lands with the parser (M1b); until then it accepts every
 * file so the rest of the driver can be built and run. */
int stage_parse(Session *s, FileId root) {
    (void)s;
    (void)root;
    return 0;
}
