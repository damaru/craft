// dump: sir
// q: Q143 Q401
// A top-level `var` global is marked `var` in the body's globals table; its
// access is inside `unsafe`, and globals are never dropped at exit.
var G: i32 = 1;

fn read() -> i32 {
    unsafe { return G; }
}

fn write() -> void {
    unsafe { G = 3; }
}

fn bump() -> i32 {
    unsafe {
        G += 1;
        return G;
    }
}

fn main() -> i32 {
    write();
    return read() + bump();
}
