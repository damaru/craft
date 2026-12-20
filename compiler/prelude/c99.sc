// C99 library table (Q73), hand-written subset for the native slice.
//
// This is a compiler-provided SafeC unit: a bodiless `unsafe fn` declaration
// is legal here and names a symbol the link step provides.  Every declaration
// carries the standard header C99 clause 7 declares it in as a trailing
// `// header: <name.h>` comment, so the cinclude side (Q65 source 2) can emit
// the include and emit no prototype of its own.  Types use the §13.2 mapping:
// `c_*` for platform-sized C integers, `usize`/`isize` for `size_t`/`ptrdiff_t`,
// `ptr const T` for `const T *`, and the `<stdint.h>` types (which are SafeC
// primitives) where C99 uses them.  C99 `restrict` is dropped (Q73).
//
// Object-like macros (EOF, CHAR_BIT, SEEK_*, EXIT_*, INT8_MIN..UINT64_MAX, ...)
// are deliberately not entries of this table: Q73 excludes a name that C99
// allows to be only a macro, and the slice admits them by probing the C
// preprocessor instead (plan requirement 5c).  <stdint.h>, <stdbool.h>,
// <stddef.h> and <limits.h> declare no functions; their types are primitives
// and their macro constants are handled by that same probe.

// The macro-only headers below declare nothing in SafeC (their types are
// primitives), but they are part of the cinclude whitelist the C preprocessor
// probe runs over.  The marker comments name them for the single-source set.
// header: <stdint.h>
// header: <stdbool.h>
// header: <stddef.h>
// header: <limits.h>

// ---- <stdio.h> ----

// FILE is the opaque foreign type <stdio.h> declares (Q74): usable only as a
// pointee of ptr/ptr const, with no fields, size or Zeroable satisfaction.
extern "C" {
    type FILE;                                                                // header: <stdio.h>
    var stdin: ptr FILE;                                                      // header: <stdio.h>
    var stdout: ptr FILE;                                                     // header: <stdio.h>
    var stderr: ptr FILE;                                                     // header: <stdio.h>
}

unsafe fn printf(fmt: ptr const c_char, ...) -> c_int;                        // header: <stdio.h>
unsafe fn fprintf(f: ptr FILE, fmt: ptr const c_char, ...) -> c_int;          // header: <stdio.h>
unsafe fn sprintf(s: ptr c_char, fmt: ptr const c_char, ...) -> c_int;        // header: <stdio.h>
unsafe fn snprintf(s: ptr c_char, n: usize, fmt: ptr const c_char, ...) -> c_int; // header: <stdio.h>
unsafe fn puts(s: ptr const c_char) -> c_int;                                 // header: <stdio.h>
unsafe fn putchar(c: c_int) -> c_int;                                         // header: <stdio.h>
unsafe fn getchar() -> c_int;                                                 // header: <stdio.h>
unsafe fn fputs(s: ptr const c_char, f: ptr FILE) -> c_int;                   // header: <stdio.h>
unsafe fn fgetc(f: ptr FILE) -> c_int;                                        // header: <stdio.h>
unsafe fn fopen(path: ptr const c_char, mode: ptr const c_char) -> ptr FILE;  // header: <stdio.h>
unsafe fn fclose(f: ptr FILE) -> c_int;                                       // header: <stdio.h>
unsafe fn fflush(f: ptr FILE) -> c_int;                                       // header: <stdio.h>
unsafe fn fread(p: ptr void, size: usize, n: usize, f: ptr FILE) -> usize;   // header: <stdio.h>
unsafe fn fwrite(p: ptr const void, size: usize, n: usize, f: ptr FILE) -> usize; // header: <stdio.h>
unsafe fn fputc(c: c_int, f: ptr FILE) -> c_int;                              // header: <stdio.h>
unsafe fn feof(f: ptr FILE) -> c_int;                                         // header: <stdio.h>
unsafe fn ferror(f: ptr FILE) -> c_int;                                       // header: <stdio.h>

// ---- <stdlib.h> ----

unsafe fn malloc(n: usize) -> ptr void;                                       // header: <stdlib.h>
unsafe fn calloc(n: usize, size: usize) -> ptr void;                          // header: <stdlib.h>
unsafe fn realloc(p: ptr void, size: usize) -> ptr void;                      // header: <stdlib.h>
unsafe fn free(p: ptr void) -> void;                                          // header: <stdlib.h>
unsafe fn exit(status: c_int) diverges;                                       // header: <stdlib.h>
unsafe fn abort() diverges;                                                   // header: <stdlib.h>
unsafe fn atoi(s: ptr const c_char) -> c_int;                                 // header: <stdlib.h>
unsafe fn strtol(s: ptr const c_char, end: ptr ptr c_char, base: c_int) -> c_long; // header: <stdlib.h>
unsafe fn strtoul(s: ptr const c_char, end: ptr ptr c_char, base: c_int) -> c_ulong; // header: <stdlib.h>
unsafe fn getenv(name: ptr const c_char) -> ptr c_char;                       // header: <stdlib.h>
unsafe fn rand() -> c_int;                                                    // header: <stdlib.h>

// ---- <string.h> ----

unsafe fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;       // header: <string.h>
unsafe fn memmove(d: ptr void, s: ptr const void, n: usize) -> ptr void;      // header: <string.h>
unsafe fn memset(d: ptr void, c: c_int, n: usize) -> ptr void;                // header: <string.h>
unsafe fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;    // header: <string.h>
unsafe fn memchr(s: ptr const void, c: c_int, n: usize) -> ptr void;          // header: <string.h>
unsafe fn strlen(s: ptr const c_char) -> usize;                               // header: <string.h>
unsafe fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;          // header: <string.h>
unsafe fn strncmp(a: ptr const c_char, b: ptr const c_char, n: usize) -> c_int; // header: <string.h>
unsafe fn strcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;           // header: <string.h>
unsafe fn strncpy(d: ptr c_char, s: ptr const c_char, n: usize) -> ptr c_char; // header: <string.h>
unsafe fn strcat(d: ptr c_char, s: ptr const c_char) -> ptr c_char;           // header: <string.h>
unsafe fn strerror(errnum: c_int) -> ptr c_char;                              // header: <string.h>

// ---- <math.h> ----
//
// C `double` maps to f64 and C `float` to f32 (§13.2, Q119); the table carries
// the `double` forms.

unsafe fn sqrt(x: f64) -> f64;                                                // header: <math.h>
unsafe fn fabs(x: f64) -> f64;                                                // header: <math.h>
unsafe fn floor(x: f64) -> f64;                                               // header: <math.h>
unsafe fn ceil(x: f64) -> f64;                                                // header: <math.h>
unsafe fn pow(x: f64, y: f64) -> f64;                                         // header: <math.h>
unsafe fn fmod(x: f64, y: f64) -> f64;                                        // header: <math.h>
unsafe fn sin(x: f64) -> f64;                                                 // header: <math.h>
unsafe fn cos(x: f64) -> f64;                                                 // header: <math.h>

// ---- <ctype.h> ----

unsafe fn isalpha(c: c_int) -> c_int;                                         // header: <ctype.h>
unsafe fn isdigit(c: c_int) -> c_int;                                         // header: <ctype.h>
unsafe fn isspace(c: c_int) -> c_int;                                         // header: <ctype.h>
unsafe fn isascii(c: c_int) -> c_int;                                         // header: <ctype.h>
unsafe fn toupper(c: c_int) -> c_int;                                         // header: <ctype.h>
unsafe fn tolower(c: c_int) -> c_int;                                         // header: <ctype.h>
