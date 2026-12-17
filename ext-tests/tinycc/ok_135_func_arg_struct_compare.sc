// source: refs/tinycc/tests/tests2/135_func_arg_struct_compare.c
// tags: portable c89 needs-libc
// run: done
// c-note: field str renamed text (str is a type name in SafeC).
use io = cinclude("stdio.h");
struct string_s { text: ptr const c_char, len: i32 }
fn dummy(fpath: string_s, dump_arg: bool) -> void {
    if (dump_arg) {
    }
    if (fpath.len == 0) {
    }
}
fn main() -> i32 {
    var a: i32 = 1;
    var lit: [5]c_char = ['g' as c_char, 'g' as c_char, '.' as c_char, 'v' as c_char, 0 as c_char];
    var x: string_s = string_s { text: null, len: 0 };
    x.text = (&lit[0]) as ptr const c_char;
    x.len = 4;
    dummy(x, a == 0);
    io.printf("done\n");
    return 0;
}
