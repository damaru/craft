// source: refs/zig/test/behavior/ref_var_in_if_after_if_2nd_switch_prong.zig
// tags: portable zig
// c-note: switch/if nesting with slice passed onward modelled with bool flags and one-char array for "aoeu"; ok global kept as var
enum Num { One, Two }

var ok: bool = false;

fn a(x_first: c_uchar) -> void {
    if (x_first == ('a' as c_uchar)) {
        ok = true;
    }
}

fn foo(c: bool, k: Num, c2: bool, b_first: c_uchar) -> void {
    match (k) {
        Num.Two => {}
        Num.One => {
            if (c) {
                var output_path: c_uchar = b_first;
                if (c2) {}
                a(output_path);
            }
        }
    }
}

fn main() -> i32 {
    ok = false;
    foo(true, Num.Two, false, ('a' as c_uchar));
    if (ok) {
        return 1;
    }
    ok = false;
    foo(false, Num.One, false, ('a' as c_uchar));
    if (ok) {
        return 1;
    }
    ok = false;
    foo(true, Num.One, false, ('a' as c_uchar));
    if (!ok) {
        return 1;
    }
    return 0;
}
