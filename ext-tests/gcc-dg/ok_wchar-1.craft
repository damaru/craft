// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/wchar-1.c
// tags: portable needs-cpp
// c-note: __WCHAR_TYPE__ is signed c_int here so L'\x0'-1 < 0 is true; #if branch kept; __builtin_abort -> hand extern abort
extern "C" {
    fn abort() -> void;
}

fn main() -> i32 {
    var c: c_int = -1;
    if (c > 0) {
        abort();
    } else {
        if (c < 0) {
            abort();
        }
    }
    return 0;
}
