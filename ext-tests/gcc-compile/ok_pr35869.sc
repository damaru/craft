// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr35869.c
// tags: portable c89
// c-note: the string literals returned by debug_register are named str
// c-note: consts reached through raw_ptr (a literal does not coerce to
// c-note: ptr const c_char in an item). op[i].carg1 reads are sequenced
// c-note: through a struct temp inside unsafe. The second loop counter is
// c-note: renamed i2 in SafeC (a second for(var i) in one block is a
// c-note: redeclaration); the local op array zero-fills via a repeat.
struct texture_stage_op { carg1: c_uint, carg2: c_uint, carg0: c_uint, aarg1: c_uint, aarg2: c_uint, aarg0: c_uint, dst: c_uint }
const reg0_str: str = "GL_REG_0_ATI";
const reg2_str: str = "GL_REG_2_ATI";
const zero_str: str = "GL_ZERO";
const one_str: str = "GL_ONE";
const unk_str: str = "Unknown register\n";
fn debug_register(reg: c_uint) -> ptr const c_char {
    match (reg) {
        0x8921 => { unsafe { return raw_ptr(reg0_str) as ptr const c_char; } }
        0x8923 => { unsafe { return raw_ptr(reg2_str) as ptr const c_char; } }
        0 => { unsafe { return raw_ptr(zero_str) as ptr const c_char; } }
        1 => { unsafe { return raw_ptr(one_str) as ptr const c_char; } }
        default => { unsafe { return raw_ptr(unk_str) as ptr const c_char; } }
    }
}
fn find_tmpreg(op: ptr texture_stage_op) -> c_uint {
    var tex_used: [8]i32 = [0, ..];
    for (var i: i32 = 0; i < 8; i += 1) {
        var cv: c_uint = 0;
        unsafe {
            var el: texture_stage_op = op[i as usize];
            cv = el.carg1;
        }
        if (cv == 2) { tex_used[i as usize] = 1; }
    }
    for (var i2: i32 = 1; i2 < 6; i2 += 1) {
        if (tex_used[i2 as usize] == 0) { return (0x8921 as c_uint) + (i2 as c_uint); }
    }
    return 0;
}
extern "C" {
    fn f(s: ptr const c_char) -> void;
}
fn g() -> void {
    var op: [8]texture_stage_op = [texture_stage_op { carg1: 0, carg2: 0, carg0: 0, aarg1: 0, aarg2: 0, aarg0: 0, dst: 0 }, ..];
    var tmparg: c_uint = find_tmpreg((&op[0]) as ptr texture_stage_op);
    if (tmparg == 0) { return; }
    var dstreg: c_uint = tmparg;
    f(debug_register(dstreg));
}
