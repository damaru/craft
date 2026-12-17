// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020404-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: bit-field user_set_vma:1 is a plain c_uint flag (only 0/1);
// c-note: enum bfd_boolean members false/true clash with SafeC bool literals
// c-note: and become BoolFalse/BoolTrue; static locals foo_bfd/foo_section
// c-note: and hello are file-scope vars; helper definitions are placed
// c-note: before dump_bfd_file since SafeC has no forward declarations;
// c-note: pointer field accesses and pointer casts use unsafe; 0xdeadbeef is built from
// c-note: 16-bit chunks because it exceeds the signed literal range;
// c-note: bfd_set_section_flags and bfd_set_section_contents return a
// c-note: Boolean although C falls off the end, since the value is ignored.
use libc = cinclude("stdlib.h");
enum Boolean { BoolFalse, BoolTrue }
struct BfdStruct { x: i32 }
struct AsectionStruct {
    user_set_vma: c_uint,
    vma: c_ulonglong,
    lma: c_ulonglong,
    alignment_power: c_uint,
    entsize: c_uint,
}
var foo_bfd: BfdStruct = BfdStruct { x: 0 };
var foo_section: AsectionStruct = AsectionStruct {
    user_set_vma: 0,
    vma: 0 as c_ulonglong,
    lma: 0 as c_ulonglong,
    alignment_power: 0,
    entsize: 0,
};
var hello: [6]c_char = [104, 101, 108, 108, 111, 0];
const secname: [8]c_char = [46, 110, 101, 119, 115, 101, 99, 0];
fn bfd_openw_with_cleanup(filename: ptr c_char, target: ptr const c_char, mode: ptr c_char) -> ptr BfdStruct {
    unsafe {
        return (&foo_bfd) as ptr BfdStruct;
    }
}
fn bfd_make_section_anyway(abfd: ptr BfdStruct, name: ptr const c_char) -> ptr AsectionStruct {
    unsafe {
        return (&foo_section) as ptr AsectionStruct;
    }
}
fn bfd_set_section_size(abfd: ptr BfdStruct, sec: ptr AsectionStruct, val: c_ulonglong) -> Boolean {
    return Boolean.BoolTrue;
}
fn bfd_set_section_flags(abfd: ptr BfdStruct, sec: ptr AsectionStruct, flags: c_uint) -> Boolean {
    return Boolean.BoolFalse;
}
fn bfd_set_section_contents(abfd: ptr BfdStruct, section: ptr AsectionStruct, data: ptr void, offset: c_longlong, count: c_ulonglong) -> Boolean {
    if (count != 0x1eadbeef as c_ulonglong) {
        libc.abort();
    }
    return Boolean.BoolFalse;
}
fn dump_bfd_file(filename: ptr c_char, mode: ptr c_char, target: ptr c_char, vaddr: c_ulonglong, buf: ptr c_char, len: i32) -> void {
    var obfd: ptr BfdStruct = null;
    var osection: ptr AsectionStruct = null;
    obfd = bfd_openw_with_cleanup(filename, target as ptr const c_char, mode);
    unsafe {
        osection = bfd_make_section_anyway(obfd, (&secname[0]) as ptr const c_char);
    }
    var r1: Boolean = bfd_set_section_size(obfd, osection, len as c_ulonglong);
    unsafe {
        (*osection).lma = vaddr;
        (*osection).vma = (*osection).lma;
        (*osection).user_set_vma = Boolean.BoolTrue as c_uint;
        (*osection).alignment_power = 0 as c_uint;
    }
    var r2: Boolean = bfd_set_section_flags(obfd, osection, 0x203 as c_uint);
    unsafe {
        (*osection).entsize = 0 as c_uint;
    }
    unsafe {
        var r3: Boolean = bfd_set_section_contents(obfd, osection, buf as ptr void, 0 as c_longlong, len as c_ulonglong);
    }
}
fn main() -> i32 {
    var vaddr: c_ulonglong = (((0xdead as u64) << 16) | (0xbeef as u64)) as c_ulonglong;
    unsafe {
        dump_bfd_file(null, null, null, vaddr, (&hello[0]) as ptr c_char, 0x1eadbeef as i32);
    }
    libc.exit(0);
    return 0;
}
