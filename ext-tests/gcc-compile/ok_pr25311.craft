// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr25311.c
// tags: portable c89 needs-cpp
// c-note: the dg-skip-if line is dropped. Qnil has no extern-data
// c-note: form (TI-43), so it is a defined var global read inside
// c-note: unsafe. The parameter w is renamed wp because a value and
// c-note: the struct tag w would collide. Ternaries on set_height
// c-note: are sequenced as if/else; field reads through wp/c are
// c-note: inside unsafe. The extern fn use is renamed use_node (use is a
// c-note: keyword).
struct w {
    top: i32,
    left: i32,
    height: i32,
    width: i32,
    next: ptr w,
    parent: ptr w,
    child: ptr w
}
var Qnil: ptr w = null;
extern "C" {
    fn use_node(n: ptr w) -> void;
}
fn set_size(wp: ptr w, new_size: i32, nodelete: i32, set_height: i32) -> void {
    var old_size: i32 = 0;
    unsafe {
        if (set_height != 0) {
            old_size = (*wp).height;
        } else {
            old_size = (*wp).width;
        }
    }
    var qv: ptr w = null;
    var parentp: ptr w = null;
    unsafe {
        qv = Qnil;
        parentp = (*wp).parent;
    }
    if ((nodelete != 0) || (parentp == qv)) {
        var last_pos: i32 = 0;
        var last_old_pos: i32 = 0;
        var pos: i32 = 0;
        var old_pos: i32 = 0;
        var first: i32 = 0;
        var div_val: i32 = old_size << 1;
        unsafe {
            if (set_height != 0) {
                first = (*wp).top;
            } else {
                first = (*wp).left;
            }
        }
        last_pos = first;
        last_old_pos = 0;
        var c: ptr w = null;
        unsafe {
            c = (*wp).child;
        }
        while (c != qv) {
            unsafe {
                if (set_height != 0) {
                    old_pos = last_old_pos + (*c).height;
                } else {
                    old_pos = last_old_pos + (*c).width;
                }
            }
            pos = ((((old_pos * new_size) << 1) + old_size) / div_val);
            set_size(c, pos + first - last_pos, 1, set_height);
            last_pos = pos + first;
            last_old_pos = old_pos;
            unsafe {
                c = (*c).next;
            }
        }
        if (nodelete == 0) {
            var c2: ptr w = null;
            unsafe {
                c2 = (*wp).child;
            }
            while (c2 != qv) {
                use_node(c2);
                unsafe {
                    c2 = (*c2).next;
                }
            }
        }
    }
}
