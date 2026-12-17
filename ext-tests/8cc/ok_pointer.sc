// source: refs/8cc/test/pointer.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect(a, b) is expanded by hand to an abort-on-mismatch
// c-note: comparison; print("...") is written as the printf of the same
// c-note: Testing text. String literals behind char* become named str
// c-note: constants taken with raw_ptr inside unsafe; all dereferences,
// c-note: pointer arithmetic and ordering comparisons are inside unsafe.
// c-note: Pointer subtraction (p1 - p2, q - p) is written as a usize
// c-note: subtraction (SafeC has no pointer subtraction operator).
// c-note: sizeof of a comparison result is sizeof(i32), the C type of
// c-note: the result (SafeC comparisons yield bool). Reversed pointer
// c-note: addition (1 + &a) is written in the other order.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
const sab: str = "ab";
const sxyz: str = "xyz";
const sabcdefg: str = "abcdefg";
struct PtrTag { val: i32, next: ptr PtrTag }
fn t1() -> void {
    var a: i32 = 61;
    var b: ptr i32 = (&a) as ptr i32;
    var g: i32 = 0;
    unsafe {
        g = *b;
    }
    if (((g) as i32) != ((61) as i32)) { abort(); };
}
fn t2() -> void {
    var c: ptr const c_char = null;
    var g: i32 = 0;
    unsafe {
        c = raw_ptr(sab) as ptr const c_char;
        g = (*c) as i32;
    }
    if (((g) as i32) != ((97) as i32)) { abort(); };
}
fn t3() -> void {
    var c: ptr const c_char = null;
    var g: i32 = 0;
    unsafe {
        c = (raw_ptr(sab) as ptr const c_char) + 1;
        g = (*c) as i32;
    }
    if (((g) as i32) != ((98) as i32)) { abort(); };
}
fn t4() -> void {
    var s: [4]c_char = ['x' as c_char, 'y' as c_char, 'z' as c_char, 0];
    var c: ptr c_char = (&s[0]) as ptr c_char;
    var g: i32 = 0;
    unsafe {
        c = c + 2;
        g = (*c) as i32;
    }
    if (((g) as i32) != ((122) as i32)) { abort(); };
}
fn t5() -> void {
    var s: [4]c_char = ['x' as c_char, 'y' as c_char, 'z' as c_char, 0];
    s[0] = 65 as c_char;
    if (((s[0]) as i32) != ((65) as i32)) { abort(); };
}
fn t6() -> void {
    var node1: PtrTag = PtrTag { val: 1, next: null };
    var node2: PtrTag = PtrTag { val: 2, next: (&node1) as ptr PtrTag };
    var node3: PtrTag = PtrTag { val: 3, next: (&node2) as ptr PtrTag };
    var p: ptr PtrTag = (&node3) as ptr PtrTag;
    var g: i32 = 0;
    unsafe {
        g = (*p).val;
    }
    if (((g) as i32) != ((3) as i32)) { abort(); };
    unsafe {
        g = (*(*p).next).val;
    }
    if (((g) as i32) != ((2) as i32)) { abort(); };
    unsafe {
        g = (*(*(*p).next).next).val;
    }
    if (((g) as i32) != ((1) as i32)) { abort(); };
    unsafe {
        (*p).next = (*(*p).next).next;
        g = (*(*p).next).val;
    }
    if (((g) as i32) != ((1) as i32)) { abort(); };
}
fn t7() -> void {
    var a: i32 = 0;
    var p1: ptr i32 = null;
    var p2: ptr i32 = null;
    var gd: usize = 0;
    unsafe {
        p1 = ((&a) as ptr i32) + 1;
        p2 = p1;
        gd = ((p1) as usize) - ((p2) as usize);
    }
    if (((gd) as usize) != ((0) as usize)) { abort(); };
}
fn subtract() -> void {
    var p: ptr const c_char = null;
    var q: ptr const c_char = null;
    var gd: usize = 0;
    unsafe {
        p = raw_ptr(sabcdefg) as ptr const c_char;
        q = p + 5;
        gd = ((q) as usize) - ((p) as usize);
    }
    if (((sizeof(isize)) as usize) != ((8) as usize)) { abort(); };
    if (((gd) as usize) != ((5) as usize)) { abort(); };
}
fn compare() -> void {
    var p: ptr const c_char = null;
    unsafe {
        p = raw_ptr(sabcdefg) as ptr const c_char;
    }
    var gb: bool = false;
    unsafe {
        gb = p == (p + 1);
    }
    if (((gb) as i32) != ((0) as i32)) { abort(); };
    unsafe {
        gb = p == p;
    }
    if (((gb) as i32) != ((1) as i32)) { abort(); };
    unsafe {
        gb = p != p;
    }
    if (((gb) as i32) != ((0) as i32)) { abort(); };
    unsafe {
        gb = p != (p + 1);
    }
    if (((gb) as i32) != ((1) as i32)) { abort(); };
    unsafe {
        gb = p < p;
    }
    if (((gb) as i32) != ((0) as i32)) { abort(); };
    unsafe {
        gb = p < (p + 1);
    }
    if (((gb) as i32) != ((1) as i32)) { abort(); };
    unsafe {
        gb = p > p;
    }
    if (((gb) as i32) != ((0) as i32)) { abort(); };
    unsafe {
        gb = (p + 1) > p;
    }
    if (((gb) as i32) != ((1) as i32)) { abort(); };
    unsafe {
        gb = p >= p;
    }
    if (((gb) as i32) != ((1) as i32)) { abort(); };
    unsafe {
        gb = (p + 1) >= p;
    }
    if (((gb) as i32) != ((1) as i32)) { abort(); };
    unsafe {
        gb = p >= (p + 1);
    }
    if (((gb) as i32) != ((0) as i32)) { abort(); };
    unsafe {
        gb = p <= p;
    }
    if (((gb) as i32) != ((1) as i32)) { abort(); };
    unsafe {
        gb = p <= (p + 1);
    }
    if (((gb) as i32) != ((1) as i32)) { abort(); };
    unsafe {
        gb = (p + 1) <= p;
    }
    if (((gb) as i32) != ((0) as i32)) { abort(); };
    if (((sizeof(i32)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(i32)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(i32)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(i32)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(i32)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(i32)) as usize) != ((4) as usize)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing pointer ... ");;
    t1();
    t2();
    t3();
    t4();
    t5();
    t6();
    t7();
    subtract();
    compare();
}
