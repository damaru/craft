// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920829-1.c
// tags: portable c99 needs-libc
// c-note: The file-scope long long globals are only used in main, so
// c-note: they become locals; the value goes through a u64 local
// c-note: (E313 for a large c_longlong literal).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var cv: u64 = 2863311530;
    var c: c_longlong = cv as c_longlong;
    var c3: c_longlong = c * 3;
    if (c * 3 != c3) { abort(); }
    exit(0);
    return 0;
}
