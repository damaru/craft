// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20011109-2.c
// tags: portable c89 needs-libc
// c-note: char* pointers to string literals become named str constants.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    const c1: str = "foo";
    const c2: str = "foo";
    for (var i: i32 = 0; i < 3; i += 1) {
        if c1[i as usize] != c2[i as usize] {
            abort();
        }
    }
    exit(0);
    return 0;
}
