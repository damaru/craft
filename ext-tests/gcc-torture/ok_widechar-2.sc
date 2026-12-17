// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/widechar-2.c
// tags: portable c99 needs-libc
// c-note: wide literals have no SafeC spelling; wchar_t becomes
// c-note: c_int and L"foo" becomes the array [102, 111, 111, 0].
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
const ws: [4]c_int = [102, 111, 111, 0];
fn main() -> i32 {
    if (ws[0] != 102 || ws[1] != 111 || ws[2] != 111 || ws[3] != 0) {
        abort();
    }
    exit(0);
    return 0;
}
