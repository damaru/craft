// dump: sir
// q: Q78 Q86
// Prelude builtins lower to intrinsic call terminators: `swap`, `replace`,
// `take`, `drop` and `free` are `CL_INTRINSIC` calls listed by `intrin.def`.
fn builtins() -> i32 {
    var a: i32 = 1;
    var b: i32 = 2;
    swap(^a, ^b);
    const old: i32 = replace(^a, 3);
    var o: Option(i32) = Option.Some(1);
    const t: Option(i32) = take(^o);
    drop(o);
    drop(t);
    return old;
}

fn release() -> void {
    var p: own(i32) = box(7);
    free(p);
}

fn main() -> i32 {
    builtins();
    release();
    return 0;
}
