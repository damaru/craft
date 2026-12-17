// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000717-4.c
// tags: portable c89
// c-note: anonymous outer struct and nested struct slot are named S and
// c-note: Slot; global s is zero-initialized with an array of 4 Slot
// c-note: literals. x's read of global s.slot[0].field[!toggle] is inside
// c-note: unsafe; !toggle on i32 toggle 0 becomes idx = 1 if toggle == 0.
struct Slot { field: [6]i32 }
struct S { offset: i32, slot: [4]Slot }
var s: S = S { offset: 0, slot: [Slot { field: [0, ..] }, ..] };
fn x() -> i32 {
    unsafe {
        var toggle: i32 = 0;
        var idx: i32 = if (toggle == 0) { 1 } else { 0 };
        var r: i32 = s.slot[0].field[idx];
        return r;
    }
}
fn main() -> i32 {
    return 0;
}
