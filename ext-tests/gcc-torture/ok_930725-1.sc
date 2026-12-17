// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930725-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_strcmp becomes strcmp from an extern "C" block;
// c-note: the string literals "" and "abc" become const c_char arrays
// c-note: whose first elements are returned as ptr c_char; the global
// c-note: v is read and written inside unsafe; !strcmp becomes == 0.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
const empty_arr: [1]c_char = [0];
const abc_arr: [4]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 0];
var v: i32 = 0;
fn g() -> ptr c_char {
    return (&empty_arr[0]) as ptr c_char;
}
fn f() -> ptr c_char {
    unsafe {
        if (v == 0) {
            return g();
        }
        return (&abc_arr[0]) as ptr c_char;
    }
}
fn main() -> i32 {
    unsafe {
        v = 1;
        if (strcmp(f() as ptr const c_char, (&abc_arr[0]) as ptr const c_char) == 0) {
            exit(0);
        }
        abort();
    }
    return 0;
}
