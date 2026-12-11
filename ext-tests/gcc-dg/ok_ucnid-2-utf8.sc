// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-2-utf8.c
// tags: portable c99
// c-note: dg-do run with -std=c99; the stringification macro str(t) -> #t and the strcmp check resolved by hand: s holds "ゲ" (UTF-8 bytes), compared with the same literal via a cinclude string.h strcmp; abort via a hand-written extern.
use io = cinclude("string.h");
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    const s: str = "ゲ";
    const t: str = "ゲ";
    if (io.strcmp(raw_ptr(s) as ptr const c_char, raw_ptr(t) as ptr const c_char) != 0) {
        abort();
    }
    return 0;
}
