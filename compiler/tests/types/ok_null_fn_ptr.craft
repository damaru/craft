// q: Q83
// ISS-171: a function pointer is a plain C pointer of a function type (§4.6),
// so `null` takes an expected function type as well as an expected ptr(T)
// (§4.2).  `var f: (i32) -> i32 = null;` used to be E311 although the
// annotation named the type.
type hookfunc = (ptr void) -> void;

fn noop(arg: ptr void) -> void { }

fn use_hook(h: hookfunc) -> void {
    if (h != null) { }
}

fn main() -> i32 {
    var f: (i32) -> i32 = null;
    if (f != null) { return 1; }
    var g: hookfunc = null;
    g = noop;
    g = null;
    use_hook(null);
    return 0;
}
