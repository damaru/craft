// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20100430-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: packed attributes dropped: no sizeof/layout assertion observes them
// c-note: (only field values are read). Nested anonymous structs get names.
// c-note: noinline dropped. Field access through the ptr parameter is in unsafe
// c-note: via a local copy; global g written in unsafe.
struct packed_struct1 { cc11: c_uchar, cc12: c_uchar }
struct packed_struct2 { cc21: c_uchar, cc22: c_uchar, ss: [104]c_ushort, cc23: [13]c_uchar }
struct packed_struct { pst1: packed_struct1, pst2: [4]packed_struct2 }
struct info_t { ii: i32, buf: packed_struct }
var g: c_ushort = 0 as c_ushort;
fn dummy(s: c_ushort) -> void {
    unsafe {
        g = s;
    }
    return;
}
fn foo(info: ptr info_t) -> i32 {
    var ip: ptr info_t = info;
    unsafe {
        var i: i32 = 0;
        while (i < (((*ip).buf.pst1.cc11) as i32)) {
            var j: i32 = 0;
            while (j < (((*ip).buf.pst2[i as usize].cc22) as i32)) {
                dummy((*ip).buf.pst2[i as usize].ss[j as usize]);
                j += 1;
            }
            i += 1;
        }
    }
    return 0;
}
fn main() -> i32 {
    var info: info_t = info_t { ii: 0, buf: packed_struct { pst1: packed_struct1 { cc11: 2 as c_uchar, cc12: 0 as c_uchar } } };
    info.buf.pst2[0].cc22 = 8 as c_uchar;
    info.buf.pst2[1].cc22 = 8 as c_uchar;
    return foo((&info) as ptr info_t);
}
