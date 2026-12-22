// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr20203.c
// tags: portable c99
// c-note: The memset prototype is kept as an extern "C" fn with the
// c-note: unsigned long spellings. s->size and s->contents reads and
// c-note: contents + dummy_offset are sequenced inside unsafe through
// c_longlong/usize temps.
struct asection {
    size: c_ulong,
    contents: ptr c_uchar
}
extern "C" {
    fn memset(d: ptr void, c: i32, n: c_ulong) -> ptr void;
}
fn _bfd_mips_elf_finish_dynamic_sections(s: ptr asection) -> i32 {
    var dummy_offset: c_longlong = 0;
    var dest: ptr c_uchar = null;
    unsafe {
        dummy_offset = ((*s).size as c_longlong) - 16;
        dest = (*s).contents + (dummy_offset as usize);
    }
    unsafe {
        memset(dest as ptr void, 0, 16 as c_ulong);
    }
    return 1;
}
