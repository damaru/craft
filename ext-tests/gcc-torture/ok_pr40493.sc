// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr40493.c
// tags: portable c89 needs-libc
// c-note: the 42 one-bit bit-fields in the union member become
// c-note: plain c_uint fields (struct BF_s); only reg16 and imm16
// c-note: are ever assigned or asserted, each with a 0/1 value that
// c-note: fits, and the array[1] checks do not depend on bit
// c-note: positions within array[0]. Union field reads/writes are
// c-note: in unsafe; x00/x01/y00/y01 definitions are kept.
extern "C" {
    fn abort() -> void;
}
struct BF_s {
    reg8: c_uint,
    reg16: c_uint,
    reg32: c_uint,
    reg64: c_uint,
    floatreg: c_uint,
    regmmx: c_uint,
    regxmm: c_uint,
    regymm: c_uint,
    control: c_uint,
    debug: c_uint,
    test_f: c_uint,
    sreg2: c_uint,
    sreg3: c_uint,
    imm1: c_uint,
    imm8: c_uint,
    imm8s: c_uint,
    imm16: c_uint,
    imm32: c_uint,
    imm32s: c_uint,
    imm64: c_uint,
    disp8: c_uint,
    disp16: c_uint,
    disp32: c_uint,
    disp32s: c_uint,
    disp64: c_uint,
    acc: c_uint,
    floatacc: c_uint,
    baseindex: c_uint,
    inoutportreg: c_uint,
    shiftcount: c_uint,
    jumpabsolute: c_uint,
    esseg: c_uint,
    regmem: c_uint,
    mem: c_uint,
    byte_f: c_uint,
    word_f: c_uint,
    dword: c_uint,
    fword: c_uint,
    qword: c_uint,
    tbyte: c_uint,
    xmmword: c_uint,
    ymmword: c_uint,
    unspecified: c_uint,
    anysize: c_uint
}
union i386_operand_type {
    bitfield: BF_s,
    array: [2]c_uint
}
var x00: c_uint = 0;
var x01: c_uint = 0;
var y00: c_uint = 0;
var y01: c_uint = 0;
fn zero_bf() -> BF_s {
    return BF_s { reg8: 0, reg16: 0, reg32: 0, reg64: 0, floatreg: 0, regmmx: 0, regxmm: 0, regymm: 0, control: 0, debug: 0, test_f: 0, sreg2: 0, sreg3: 0, imm1: 0, imm8: 0, imm8s: 0, imm16: 0, imm32: 0, imm32s: 0, imm64: 0, disp8: 0, disp16: 0, disp32: 0, disp64: 0, acc: 0, floatacc: 0, baseindex: 0, inoutportreg: 0, shiftcount: 0, jumpabsolute: 0, esseg: 0, regmem: 0, mem: 0, byte_f: 0, word_f: 0, dword: 0, fword: 0, qword: 0, tbyte: 0, xmmword: 0, ymmword: 0, unspecified: 0, anysize: 0 };
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var a: i386_operand_type = i386_operand_type { bitfield: zero_bf() };
    var b: i386_operand_type = i386_operand_type { bitfield: zero_bf() };
    var c: i386_operand_type = i386_operand_type { bitfield: zero_bf() };
    var d: i386_operand_type = i386_operand_type { bitfield: zero_bf() };
    unsafe {
        a.bitfield.reg16 = 1;
        a.bitfield.imm16 = 0;
        a.array[1] = 22;
        b = a;
        x00 = b.array[0];
        x01 = b.array[1];
        c = b;
        y00 = c.array[0];
        y01 = c.array[1];
        d = c;
        if (d.bitfield.reg16 != 1) {
            abort();
        }
        if (d.bitfield.imm16 != 0) {
            abort();
        }
        if (d.array[1] != 22) {
            abort();
        }
    }
    return 0;
}
