// foreach.sc: the foreach example of spec 3.5 as a compile-time function (E2a).
// The list is a token of an array literal; `$list[i]` and `$block(...)` are splices.

unsafe fn print_i32(x: i32) -> void;

comptime fn foreach(list: token, block: token) -> token {
    return quote {
        for i in 0..$list.length {
            $block($list[i]);
        }
    };
}

fn main() -> void {
    foreach([1, 2, 3], (item) => { unsafe { print_i32(item); } });
}
