// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000412-1.c
// tags: portable c89 needs-libc
// c-note: register dropped; global i becomes const c_short since it is
// c-note: never modified. wordlist stays a file-scope var array because a
// c-note: const initializer containing null is rejected (E601), so its
// c-note: uses are inside unsafe. The C unsigned index 207u + i wraps to
// c-note: 206; the value is computed as i32 207 + (-1) and cast to usize.
const i: c_short = -1;
var wordlist: [207]ptr const c_char = [null, ..];
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo() -> ptr (ptr const c_char) {
    unsafe {
        var idx: i32 = 207 + (i as i32);
        var wordptr: ptr (ptr const c_char) = (&wordlist[idx]) as ptr (ptr const c_char);
        return wordptr;
    }
}
fn main() -> i32 {
    unsafe {
        if (foo() != ((&wordlist[206]) as ptr (ptr const c_char))) {
            abort();
        }
        exit(0);
    }
    return 0;
}
