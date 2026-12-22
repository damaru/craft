// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-2.c
// tags: portable c99
// c-note: dg-do run with -std=c99; the stringification macro str(t) -> #t and the strcmp check resolved by hand: the UCN \u30b2 in both the stringified argument and the literal is the ゲ character (UTF-8 bytes), compared via a cinclude string.h strcmp; abort via a hand-written extern.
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
