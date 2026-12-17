// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960117-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: aligned/packed attributes are dropped; no sizeof or byte
// c-note: reads test the layout. get_id falls off the end in C; its
// c-note: result is unused, so it returns 0. Union and global accesses
// c-note: and the pointer store are inside unsafe.
type COUNT = c_short;
type TEXT = c_char;
type WORD = c_ushort;
union T_VALS { id: ptr c_char }
struct T_VAL { pos: COUNT, vals: T_VALS }
type VALS = T_VALS;
type VAL = T_VAL;
var id_space: [2][33]c_char = [[0, ..], [0, ..]];
var curval: VAL = VAL { pos: 0, vals: VALS { id: null } };
var idc: c_short = 0;
var cur_line: i32 = 0;
var char_pos: i32 = 0;
extern "C" {
    fn exit(status: c_int) -> void;
}
fn get_id(c: c_char) -> WORD {
    unsafe {
        var p: ptr c_char = curval.vals.id;
        p[(0 as usize)] = c;
    }
    return 0;
}
fn get_tok() -> WORD {
    var c: c_char = 'c' as c_char;
    unsafe {
        curval.vals.id = (&id_space[idc as usize][(0 as usize)]) as ptr c_char;
        curval.pos = (((cur_line << 10) | char_pos) as COUNT);
    }
    return get_id(c);
}
fn main() -> i32 {
    get_tok();
    exit(0);
    return 0;
}
