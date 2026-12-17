// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20051113-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((packed)) and (noinline) are dropped; stores and
// c-note: loads both go through the SafeC layout so the flexible List[0]
// c-note: member becomes a fixed [3]Union matching the allocation size;
// c-note: 0x101010101 is built from a u64 local because the literal does
// c-note: not fit the checked c_ulonglong literal range; all pointer and
// c-note: union field work is inside unsafe.
use libc = cinclude("stdlib.h");
use strs = cinclude("string.h");
struct Struct1 {
    a: c_short,
    b: c_ushort,
    c: c_ushort,
    Count: c_ulonglong,
    Count2: c_longlong,
}
struct Struct2 {
    a: c_short,
    b: c_ushort,
    c: c_ushort,
    d: c_ulonglong,
    e: c_longlong,
    f: c_longlong,
}
union Union {
    a: Struct1,
    b: Struct2,
}
struct Struct3 {
    Count: i32,
    List: [3]Union,
}
extern "C" {
    fn abort() -> void;
}
fn Sum(instrs: ptr Struct3) -> c_ulonglong {
    var count: c_ulonglong = 0 as c_ulonglong;
    unsafe {
        for (var i: i32 = 0; i < (*instrs).Count; i += 1) {
            count += (*instrs).List[i].a.Count;
        }
    }
    return count;
}
fn Sum2(instrs: ptr Struct3) -> c_longlong {
    var count: c_longlong = 0 as c_longlong;
    unsafe {
        for (var i: i32 = 0; i < (*instrs).Count; i += 1) {
            count += (*instrs).List[i].a.Count2;
        }
    }
    return count;
}
fn main() -> i32 {
    var big: u64 = 0x101010101;
    var p: ptr Struct3 = null;
    unsafe {
        p = libc.malloc(sizeof(i32) + (3 as usize) * sizeof(Union)) as ptr Struct3;
        strs.memset(p as ptr void, 0, sizeof(i32) + (3 as usize) * sizeof(Union));
        (*p).Count = 3;
        (*p).List[0].a.Count = 555 as c_ulonglong;
        (*p).List[1].a.Count = 999 as c_ulonglong;
        (*p).List[2].a.Count = big as c_ulonglong;
        (*p).List[0].a.Count2 = 555 as c_longlong;
        (*p).List[1].a.Count2 = 999 as c_longlong;
        (*p).List[2].a.Count2 = big as c_longlong;
    }
    if (Sum(p) != (555 as c_ulonglong) + (999 as c_ulonglong) + (big as c_ulonglong)) {
        abort();
    }
    if (Sum2(p) != (555 as c_longlong) + (999 as c_longlong) + (big as c_longlong)) {
        abort();
    }
    return 0;
}
