// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr38554.c
// tags: portable c89
// c-note: sample folds to c_ulong and tuple* to ptr ptr sample.
// c-note: the enum type is renamed fn_kind and its field func
// c-note: (function collides in both roles). The anonymous union
// c-note: is named cmd_u. col/plane are uninitialized in C and
// c-note: zero here. Union member reads and the double-pointer
// c-note: indexing are inside unsafe.
type sample = c_ulong;
struct pam {
    maxval: sample,
}
enum fn_kind { FN_MULTIPLY, FN_DIVIDE, FN_ADD, FN_SUBTRACT, FN_MIN, FN_MAX, FN_AND, FN_OR, FN_XOR, FN_NOT, FN_SHIFTLEFT, FN_SHIFTRIGHT }
union cmd_u { divisor: f32, shiftCount: c_uint }
struct cmdlineInfo {
    func: fn_kind,
    u: cmd_u,
}
fn applyFunction(cmdline: cmdlineInfo, inpam: pam, outpam: pam, inputRow: ptr ptr sample, outputRow: ptr ptr sample) -> void {
    var divisor: f32 = 0.0;
    unsafe { divisor = cmdline.u.divisor; }
    var oneOverDivisor: f32 = (1.0 as f32) / divisor;
    var col: i32 = 0;
    {
        var plane: i32 = 0;
        var inSample: sample = 0;
        unsafe {
            var row: ptr sample = inputRow[col as usize];
            inSample = row[plane as usize];
        }
        var outSample: sample = 0;
        match (cmdline.func) {
            fn_kind.FN_DIVIDE => {
                var fv: f32 = ((inSample as f32) * oneOverDivisor) + (0.5 as f32);
                outSample = (fv as c_uint) as sample;
            }
            fn_kind.FN_SHIFTLEFT => {
                var shiftc: c_uint = 0;
                unsafe { shiftc = cmdline.u.shiftCount; }
                outSample = (inSample << (shiftc as i32)) & outpam.maxval;
            }
            default => {}
        }
        var res: sample = outSample;
        if (outpam.maxval < outSample) {
            res = outpam.maxval;
        }
        unsafe {
            var orow: ptr sample = outputRow[col as usize];
            orow[plane as usize] = res;
        }
    }
}
