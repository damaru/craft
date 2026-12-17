// source: refs/tinycc/tests/tests2/97_utf8_string_literal.c
// tags: portable c99 needs-libc needs-cpp
// run: 0068 0065 006C 006C 006F 0024 0024 4F60 597D 00A2 00A2 4E16 754C 20AC 20AC 0077 006F 0072 006C 0064 
// c-note: The UCN spelling expands to the same UTF-8 bytes, held in
// c-note: c_char arrays for strcmp. wchar_t L-string concretised to
// c-note: an i32 codepoint array (SafeC has no wide strings); the
// c-note: %04X loop prints the codepoints.
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
use st = cinclude("stdlib.h");
const cz1: [13]c_char = [209 as c_char, 141 as c_char, 97 as c_char, 117 as c_char, 44 as c_char, 32 as c_char, 115 as c_char, 118 as c_char, 196 as c_char, 155 as c_char, 116 as c_char, 101 as c_char, 0 as c_char];
const cz2: [13]c_char = [209 as c_char, 141 as c_char, 97 as c_char, 117 as c_char, 44 as c_char, 32 as c_char, 115 as c_char, 118 as c_char, 196 as c_char, 155 as c_char, 116 as c_char, 101 as c_char, 0 as c_char];
fn main() -> i32 {
    var r: c_int = cs.strcmp((&cz1[0]) as ptr const c_char, (&cz2[0]) as ptr const c_char);
    if (r != (0 as c_int)) {
        st.abort();
    }
    var s: [21]i32 = [104, 101, 108, 108, 111, 36, 36, 20320, 22909, 162, 162, 19990, 30028, 8364, 8364, 119, 111, 114, 108, 100, 0];
    var i: i32 = 0;
    while (true) {
        if (s[i] == 0) { break; }
        io.printf("%04X ", s[i]);
        i += 1;
    }
    io.printf("\n");
    return 0;
}
