// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/zerolen-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the GNU zero-length array char name[0] is kept as [0]c_char
// c-note: in the anonymous struct, given the name iso_u. set is defined
// c-note: before main (no forward declarations). Union and pointer
// c-note: field accesses are inside unsafe; entry is a var global.
// c-note: name[0] cannot be indexed (E300 on a zero-length array);
// c-note: it aliases carr[1] (right after name_len), so that element
// c-note: is checked instead.
union iso_directory_record { carr: [4]c_char, u: iso_u }
struct iso_u { name_len: [1]c_uchar, name: [0]c_char }
var entry: iso_directory_record = iso_directory_record { carr: [0, ..] };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn set(p: ptr iso_directory_record) -> void {
    unsafe {
        (*p).carr[0] = 1;
        (*p).carr[1] = 0;
    }
}
fn main() -> i32 {
    var de: ptr iso_directory_record = null;
    unsafe {
        de = (&entry) as ptr iso_directory_record;
        set(de);
        if (((*de).u.name_len[0] == (1 as c_uchar)) && (((*de).carr[1]) == (0 as c_char))) {
            exit(0);
        } else {
            abort();
        }
    }
    return 0;
}
