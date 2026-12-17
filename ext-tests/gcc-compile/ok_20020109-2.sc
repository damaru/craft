// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020109-2.c
// tags: portable c89
// c-note: the typedef union becomes a named union UNI02. The field
// c-note: increments are inside unsafe; arg1 is a var parameter because
// c-note: the body assigns to it. main passes a copy of the global
// c-note: exsrt1 (read inside unsafe).
union UNI02 {
    member3: c_uchar,
    member4: c_short,
    member5: c_uint
}
struct srt_dat_t {
    un2: UNI02,
    member1: c_ulong,
    member2: c_short
}
var exsrt1: srt_dat_t = srt_dat_t {};
fn extern_test(var arg1: srt_dat_t) -> void {
    unsafe {
        arg1.un2.member3 = arg1.un2.member3 + (1 as c_uchar);
        arg1.member1 = arg1.member1 + (1 as c_ulong);
        arg1.member2 = arg1.member2 + (1 as c_short);
    }
}
fn main() -> i32 {
    var ex_copy: srt_dat_t = srt_dat_t {};
    unsafe {
        ex_copy = exsrt1;
    }
    extern_test(ex_copy);
    return 0;
}
