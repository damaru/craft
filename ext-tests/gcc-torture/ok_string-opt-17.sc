// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/string-opt-17.c
// tags: portable c89 needs-libc
// c-note: the "foobarbaz" + i++ offset (post-increment as a value)
// c-note: and check2's static counter (now a var global) are
// c-note: sequenced explicitly inside unsafe; expected memcmp
// c-note: strings become const c_char arrays so they can be taken
// c-note: as ptr const void. test1's size_t parameter is declared
// c-note: var because i++ assigns to it.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn strcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
const foobarbaz: [10]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 'b' as c_char, 'a' as c_char, 'r' as c_char, 'b' as c_char, 'a' as c_char, 'z' as c_char, 0];
const az_arr: [3]c_char = ['a' as c_char, 'z' as c_char, 0];
const baz_arr: [4]c_char = ['b' as c_char, 'a' as c_char, 'z' as c_char, 0];
var static_r: usize = (5 as usize);
fn test1(s: ptr c_char, var i_v: usize) -> usize {
    unsafe {
        var off: usize = i_v;
        i_v = i_v + (1 as usize);
        strcpy(s, ((&foobarbaz[0]) as ptr const c_char) + off);
    }
    return i_v;
}
fn check2() -> usize {
    var rv: usize = (0 as usize);
    unsafe {
        static_r = static_r + (1 as usize);
        rv = static_r;
    }
    return rv;
}
fn test2(s: ptr c_char) -> void {
    unsafe {
        var off: usize = check2();
        strcpy(s, ((&foobarbaz[0]) as ptr const c_char) + off);
    }
}
fn main() -> i32 {
    var buf: [10]c_char = [0, ..];
    unsafe {
        var bp: ptr c_char = (&buf[0]) as ptr c_char;
        if (test1(bp, (7 as usize)) != (8 as usize) || memcmp(bp as ptr const void, (&az_arr[0]) as ptr const c_char as ptr const void, (3 as usize)) != (0 as c_int)) {
            abort();
        }
        test2(bp);
        if (memcmp(bp as ptr const void, (&baz_arr[0]) as ptr const c_char as ptr const void, (4 as usize)) != (0 as c_int)) {
            abort();
        }
    }
    exit(0);
    return 0;
}
