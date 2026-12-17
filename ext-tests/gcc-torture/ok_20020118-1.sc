// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020118-1.c
// tags: portable c89 needs-libc
// c-note: volatile qualifiers dropped; the cast (signed char*)q is redundant;
// c-note: for(;;) becomes while true; signed char p[2] widens explicitly to
// c-note: signed int n with as i32.
extern "C" {
    fn exit(status: c_int) -> void;
}
var q: ptr c_schar = null;
var n: i32 = 0;

fn foo() -> void {
    var p: ptr c_schar = null;
    unsafe {
        while true {
            p = q; n = p[2] as i32;
            p = q; n = p[2] as i32;
            p = q; n = p[2] as i32;
            p = q; n = p[2] as i32;
            p = q; n = p[2] as i32;
            p = q; n = p[2] as i32;
            p = q; n = p[2] as i32;
            p = q; n = p[2] as i32;
            p = q; n = p[2] as i32;
            p = q; n = p[2] as i32;
            p = q; n = p[2] as i32;
        }
    }
}

fn main() -> i32 {
    exit(0);
    return 0;
}
