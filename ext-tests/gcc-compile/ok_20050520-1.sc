// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20050520-1.c
// tags: portable c89
// c-note: the local pointer is renamed sp (a variable named s
// c-note: would collide with struct s in the shared tag/value
// c-note: namespace, E201).
struct s { x: [4]i32 }
var gs: s = s { x: [0, 0, 0, 0] };
fn bar() -> void {
    var sp: ptr s = null;
    unsafe {
        sp = (&gs) as ptr s;
    }
    for (var i: i32 = 0; i < 4; i += 1) {
        unsafe {
            var ep: ptr c_char = (&(*sp).x[i as usize]) as ptr c_char;
            ep[0 as usize] = 0;
        }
    }
}
