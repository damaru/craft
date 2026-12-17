// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/strct-pack-4.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the packed attribute is dropped (no layout or sizeof is
// c-note: observed; only the two fields are stored and compared).
// c-note: three_char_t is renamed Three_s; hex literals become
// c-note: decimal values converted as c_uchar/c_ushort.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct Three_s { a: c_uchar, b: c_ushort }
fn my_set_a() -> c_uchar {
    return 171 as c_uchar;
}
fn my_set_b() -> c_ushort {
    return 4660 as c_ushort;
}
fn main() -> i32 {
    var three_char: Three_s = Three_s { a: 0 as c_uchar, b: 0 as c_ushort };
    three_char.a = my_set_a();
    three_char.b = my_set_b();
    if (three_char.a != (171 as c_uchar) || three_char.b != (4660 as c_ushort)) {
        abort();
    }
    exit(0);
    return 0;
}
