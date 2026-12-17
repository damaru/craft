// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/PYRBUG.c
// tags: portable c89
struct Point { v: i32, h: i32 }
struct Rect { top: i32, left: i32, bottom: i32, right: i32 }
fn x_PtInRect(pt: Point, r: ptr Rect) -> i32 {
    unsafe {
        return ((pt.v >= (*r).top) && (pt.v < (*r).bottom) && (pt.h >= (*r).left) && (pt.h < (*r).right)) as i32;
    }
}
