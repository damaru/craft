// source: refs/tinycc/tests/tests2/83_utf8_in_identifiers.c
// tags: portable c89 needs-libc
// run: привет=0.1
// run: Lefèvre=2
// c-note: SafeC rejects non-ASCII identifiers (E100); the two names
// c-note: become privet/lefevre. String literals keep the UTF-8
// c-note: spellings, so printed text is unchanged.
use io = cinclude("stdio.h");

const privet: f64 = 0.1;
const lefevre: i32 = 2;
fn main() -> i32 {
    io.printf("привет=%g\n", privet);
    io.printf("Lefèvre=%d\n", lefevre);
    return 0;
}
