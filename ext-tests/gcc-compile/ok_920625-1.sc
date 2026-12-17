// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920625-1.c
// tags: portable c89 gcc-ext
// c-note: the typedefs unsigned_word/signed_word/word are folded to
// c-note: c_ulong/c_long. The 8-bit bit-fields of insn_t become plain
// c_ulong fields with 255 masks on assignment (the C widths are not
// c-note: layout here; no sizeof of insn_t is taken). inline is
// c-note: dropped. The implicit-int returns of recurse and synth (no
// c-note: return statements) become void. flag_use_carry is never
// c-note: written in this file, so it is a const. The recurse
// c-note: parameter prune_flags is renamed prunefl (it would shadow
// c-note: the enum type of the same name). Enum members are qualified
// c-note: (opcode_t.ADD_CIO, prune_flags.CY_JUST_SET). test_sequence
// c-note: is an implicit declaration in C and becomes extern "C";
// c-note: recurse calls synth before its definition, as in C (no
// c-note: forward prototype). The do-while(0) macro expansions and
// c-note: comma expressions are sequenced explicitly; the ternary
// c-note: carry computations become if/else assignments to co. The
// c-note: value (unsigned long)-1 is spelled 0-1 in c_ulong. The
// c-note: constant 0x80000000 is built by multiplication (the literal
// c-note: would trip E313). All values[] and sequence[] accesses
// c-note: through the ptr parameters are inside unsafe.
enum opcode_t {
    ADD, ADD_CI, ADD_CO, ADD_CIO, SUB, SUB_CI, SUB_CO, SUB_CIO, ADC_CI,
    ADC_CO, ADC_CIO, AND, IOR, XOR, ANDC, IORC, EQV, NAND, NOR, AND_RC,
    IOR_RC, XOR_RC, ANDC_RC, IORC_RC, EQV_RC, NAND_RC, NOR_RC, AND_CC,
    IOR_CC, XOR_CC, ANDC_CC, IORC_CC, EQV_CC, NAND_CC, NOR_CC, LSHIFTR,
    ASHIFTR, SHIFTL, LSHIFTR_CO, ASHIFTR_CO, SHIFTL_CO, ROTATEL,
    ROTATEL_CO, ROTATEXL_CIO, ASHIFTR_CON, EXTS1, EXTS2, EXTU1, EXTU2,
    CLZ, CTZ, FF1, FF0, ABSVAL, NABSVAL, CMP, CPEQ, CPGE, CPGEU, CPGT,
    CPGTU, CPLE, CPLEU, CPLT, CPLTU, CPNEQ, CMPPAR, DOZ, COPY, EXCHANGE,
    COMCY
}
enum prune_flags {
    NO_PRUNE = 0,
    CY_0 = 1,
    CY_1 = 2,
    CY_JUST_SET = 4
}
struct insn_t {
    opcode: opcode_t,
    s1: c_uint,
    s2: c_uint,
    d: c_uint
}
const flag_use_carry: i32 = 1;
extern "C" {
    fn test_sequence(seq: ptr insn_t, n: i32) -> i32;
}
fn recurse(opcode: opcode_t, d: i32, s1: i32, s2: i32, v: c_ulong, cost: i32, sequence: ptr insn_t, n_insns: i32, values: ptr c_ulong, n_values: i32, goal_value: c_ulong, var allowed_cost: i32, cy: i32, prunefl: i32) -> void {
    var insn: insn_t = insn_t { opcode: opcode_t.ADD, s1: 0, s2: 0, d: 0 };
    allowed_cost -= cost;
    if (allowed_cost > 0) {
        var old_d: c_ulong = 0;
        unsafe {
            old_d = values[d];
            values[d] = v;
        }
        insn.opcode = opcode;
        insn.s1 = (s1 as c_uint) & (255 as c_uint);
        insn.s2 = (s2 as c_uint) & (255 as c_uint);
        insn.d = (d as c_uint) & (255 as c_uint);
        unsafe {
            sequence[n_insns] = insn;
        }
        synth(sequence, n_insns + 1, values, n_values, goal_value, allowed_cost, cy, prunefl);
        unsafe {
            values[d] = old_d;
        }
    } else if (goal_value == v) {
        insn.opcode = opcode;
        insn.s1 = (s1 as c_uint) & (255 as c_uint);
        insn.s2 = (s2 as c_uint) & (255 as c_uint);
        insn.d = (d as c_uint) & (255 as c_uint);
        unsafe {
            sequence[n_insns] = insn;
        }
        test_sequence(sequence, n_insns + 1);
    }
}
fn synth(sequence: ptr insn_t, n_insns: i32, values: ptr c_ulong, n_values: i32, goal_value: c_ulong, allowed_cost: i32, ci: i32, prune_hint: i32) -> void {
    var s1: i32 = 0;
    var s2: i32 = 0;
    var v: c_ulong = 0;
    var r1: c_ulong = 0;
    var r2: c_ulong = 0;
    var co: i32 = 0;
    var last_dest: i32 = 0;
    var cic: c_ulong = ci as c_ulong;
    if (n_insns > 0) {
        unsafe {
            var tmpinsn: insn_t = sequence[n_insns - 1];
            last_dest = tmpinsn.d as i32;
        }
    } else {
        last_dest = -1;
    }
    if (ci >= 0 && flag_use_carry != 0) {
        for (s1 = n_values - 1; s1 >= 0; s1 -= 1) {
            unsafe {
                r1 = values[s1];
            }
            for (s2 = s1 - 1; s2 >= 0; s2 -= 1) {
                unsafe {
                    r2 = values[s2];
                }
                if (allowed_cost <= 1 && (prune_hint & (prune_flags.CY_JUST_SET as i32)) == 0) {
                    if (last_dest >= 0 && s1 != last_dest && s2 != last_dest) {
                        continue;
                    }
                }
                {
                    var dd: c_ulong = r1 + r2 + cic;
                    if (ci != 0) {
                        if (dd <= r1) { co = 1; } else { co = 0; }
                    } else {
                        if (dd < r1) { co = 1; } else { co = 0; }
                    }
                    v = dd;
                }
                recurse(opcode_t.ADD_CIO, n_values, s1, s2, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_flags.CY_JUST_SET as i32);
                {
                    var dd: c_ulong = r1 + r2 + cic;
                    co = ci;
                    v = dd;
                }
                recurse(opcode_t.ADD_CI, n_values, s1, s2, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
                {
                    var dd: c_ulong = r1 - r2 - cic;
                    if (ci != 0) {
                        if (dd >= r1) { co = 1; } else { co = 0; }
                    } else {
                        if (dd > r1) { co = 1; } else { co = 0; }
                    }
                    v = dd;
                }
                recurse(opcode_t.SUB_CIO, n_values, s1, s2, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_flags.CY_JUST_SET as i32);
                {
                    var dd: c_ulong = r2 - r1 - cic;
                    if (ci != 0) {
                        if (dd >= r2) { co = 1; } else { co = 0; }
                    } else {
                        if (dd > r2) { co = 1; } else { co = 0; }
                    }
                    v = dd;
                }
                recurse(opcode_t.SUB_CIO, n_values, s2, s1, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_flags.CY_JUST_SET as i32);
                {
                    var dd: c_ulong = r1 - r2 - cic;
                    co = ci;
                    v = dd;
                }
                recurse(opcode_t.SUB_CI, n_values, s1, s2, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
                {
                    var dd: c_ulong = r2 - r1 - cic;
                    co = ci;
                    v = dd;
                }
                recurse(opcode_t.SUB_CI, n_values, s2, s1, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
            }
        }
    }
    for (s1 = n_values - 1; s1 >= 0; s1 -= 1) {
        unsafe {
            r1 = values[s1];
        }
        for (s2 = s1 - 1; s2 >= 0; s2 -= 1) {
            unsafe {
                r2 = values[s2];
            }
            if (allowed_cost <= 1) {
                if (last_dest >= 0 && s1 != last_dest && s2 != last_dest) {
                    continue;
                }
            }
            {
                var dd: c_ulong = r1 + r2;
                if (dd < r1) { co = 1; } else { co = 0; }
                v = dd;
            }
            recurse(opcode_t.ADD_CO, n_values, s1, s2, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_flags.CY_JUST_SET as i32);
            v = r1 + r2;
            co = ci;
            recurse(opcode_t.ADD, n_values, s1, s2, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
            {
                var dd: c_ulong = r1 - r2;
                if (dd > r1) { co = 1; } else { co = 0; }
                v = dd;
            }
            recurse(opcode_t.SUB_CO, n_values, s1, s2, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_flags.CY_JUST_SET as i32);
            {
                var dd: c_ulong = r2 - r1;
                if (dd > r1) { co = 1; } else { co = 0; }
                v = dd;
            }
            recurse(opcode_t.SUB_CO, n_values, s2, s1, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_flags.CY_JUST_SET as i32);
            v = r1 - r2;
            co = ci;
            recurse(opcode_t.SUB, n_values, s1, s2, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
            v = r2 - r1;
            co = ci;
            recurse(opcode_t.SUB, n_values, s2, s1, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
            v = r1 & r2;
            co = ci;
            recurse(opcode_t.AND, n_values, s1, s2, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
            v = r1 | r2;
            co = ci;
            recurse(opcode_t.IOR, n_values, s1, s2, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
            v = r1 ^ r2;
            co = ci;
            recurse(opcode_t.XOR, n_values, s1, s2, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
            v = r1 & (~r2);
            co = ci;
            recurse(opcode_t.ANDC, n_values, s1, s2, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
            v = r2 & (~r1);
            co = ci;
            recurse(opcode_t.ANDC, n_values, s2, s1, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
            v = r1 | (~r2);
            co = ci;
            recurse(opcode_t.IORC, n_values, s1, s2, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
            v = r2 | (~r1);
            co = ci;
            recurse(opcode_t.IORC, n_values, s2, s1, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
            v = r1 ^ (~r2);
            co = ci;
            recurse(opcode_t.EQV, n_values, s1, s2, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
        }
    }
    if (ci >= 0 && flag_use_carry != 0) {
        for (s1 = n_values - 1; s1 >= 0; s1 -= 1) {
            unsafe {
                r1 = values[s1];
            }
            if (allowed_cost <= 1 && (prune_hint & (prune_flags.CY_JUST_SET as i32)) == 0) {
                if (last_dest >= 0 && s1 != last_dest) {
                    continue;
                }
            }
            {
                var dd: c_ulong = r1 + r1 + cic;
                if (ci != 0) {
                    if (dd <= r1) { co = 1; } else { co = 0; }
                } else {
                    if (dd < r1) { co = 1; } else { co = 0; }
                }
                v = dd;
            }
            recurse(opcode_t.ADD_CIO, n_values, s1, s1, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_flags.CY_JUST_SET as i32);
            {
                var dd: c_ulong = r1 + r1 + cic;
                co = ci;
                v = dd;
            }
            recurse(opcode_t.ADD_CI, n_values, s1, s1, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
            {
                var dd: c_ulong = r1 - (1 as c_ulong) + cic;
                if (ci != 0) {
                    if (dd <= r1) { co = 1; } else { co = 0; }
                } else {
                    if (dd < r1) { co = 1; } else { co = 0; }
                }
                v = dd;
            }
            recurse(opcode_t.ADD_CIO, n_values, s1, 31, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_flags.CY_JUST_SET as i32);
            {
                var dd: c_ulong = r1 + cic;
                if (ci != 0) {
                    if (dd <= r1) { co = 1; } else { co = 0; }
                } else {
                    if (dd < r1) { co = 1; } else { co = 0; }
                }
                v = dd;
            }
            recurse(opcode_t.ADD_CIO, n_values, s1, 32, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_flags.CY_JUST_SET as i32);
            {
                var dd: c_ulong = (0 as c_ulong) - r1 - cic;
                if (ci != 0) {
                    if (dd >= (0 as c_ulong)) { co = 1; } else { co = 0; }
                } else {
                    if (dd > (0 as c_ulong)) { co = 1; } else { co = 0; }
                }
                v = dd;
            }
            recurse(opcode_t.SUB_CIO, n_values, 32, s1, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_flags.CY_JUST_SET as i32);
        }
    }
    for (s1 = n_values - 1; s1 >= 0; s1 -= 1) {
        unsafe {
            r1 = values[s1];
        }
        if (allowed_cost <= 1) {
            if (last_dest >= 0 && s1 != last_dest) {
                continue;
            }
        }
        {
            var dd: c_ulong = r1 + r1;
            if (dd < r1) { co = 1; } else { co = 0; }
            v = dd;
        }
        recurse(opcode_t.ADD_CO, n_values, s1, s1, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_flags.CY_JUST_SET as i32);
        v = r1 & (1 as c_ulong);
        co = ci;
        recurse(opcode_t.AND, n_values, s1, 33, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
        v = r1 ^ (1 as c_ulong);
        co = ci;
        recurse(opcode_t.XOR, n_values, s1, 33, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
        v = (0 as c_ulong) - (1 as c_ulong) - r1;
        co = ci;
        recurse(opcode_t.SUB, n_values, 31, s1, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
        {
            var dd: c_ulong = r1 + (1 as c_ulong);
            if (dd < r1) { co = 1; } else { co = 0; }
            v = dd;
        }
        recurse(opcode_t.ADD_CO, n_values, s1, 33, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_flags.CY_JUST_SET as i32);
        v = r1 + (1 as c_ulong);
        co = ci;
        recurse(opcode_t.ADD, n_values, s1, 33, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
        {
            var dd: c_ulong = r1 - (1 as c_ulong);
            if (dd < r1) { co = 1; } else { co = 0; }
            v = dd;
        }
        recurse(opcode_t.ADD_CO, n_values, s1, 31, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_flags.CY_JUST_SET as i32);
        {
            var dd: c_ulong = r1 - (1 as c_ulong);
            if (dd > r1) { co = 1; } else { co = 0; }
            v = dd;
        }
        recurse(opcode_t.SUB_CO, n_values, s1, 33, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_flags.CY_JUST_SET as i32);
        {
            var dd: c_ulong = (0 as c_ulong) - r1;
            if (dd > (0 as c_ulong)) { co = 1; } else { co = 0; }
            v = dd;
        }
        recurse(opcode_t.SUB_CO, n_values, 32, s1, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_flags.CY_JUST_SET as i32);
        v = (0 as c_ulong) - r1;
        co = ci;
        recurse(opcode_t.SUB, n_values, 32, s1, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
        v = r1 >> (1 as c_ulong);
        co = ci;
        recurse(opcode_t.LSHIFTR, n_values, s1, 33, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
        v = ((r1 as c_long) >> (1 as c_long)) as c_ulong;
        co = ci;
        recurse(opcode_t.ASHIFTR, n_values, s1, 33, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
        v = ((r1 as c_long) << (1 as c_long)) as c_ulong;
        co = ci;
        recurse(opcode_t.SHIFTL, n_values, s1, 33, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
        v = r1 >> (31 as c_ulong);
        co = ci;
        recurse(opcode_t.LSHIFTR, n_values, s1, 63, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
        v = ((r1 as c_long) >> (31 as c_long)) as c_ulong;
        co = ci;
        recurse(opcode_t.ASHIFTR, n_values, s1, 63, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
    }
    if (ci >= 0 && flag_use_carry != 0) {
        var econd: i32 = 0;
        if (allowed_cost <= 1) {
            if ((prune_hint & (prune_flags.CY_JUST_SET as i32)) != 0) {
                econd = 1;
            } else {
                econd = 0;
            }
        } else {
            econd = 1;
        }
        if (econd != 0) {
            {
                var dd: c_ulong = cic;
                if (ci != 0) {
                    if (dd <= (0 as c_ulong)) { co = 1; } else { co = 0; }
                } else {
                    if (dd < (0 as c_ulong)) { co = 1; } else { co = 0; }
                }
                v = dd;
            }
            recurse(opcode_t.ADD_CIO, n_values, 32, 32, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, (prune_flags.CY_JUST_SET as i32) | (prune_flags.CY_0 as i32));
            {
                var dd: c_ulong = (0 as c_ulong) - cic;
                if (ci != 0) {
                    if (dd >= (0 as c_ulong)) { co = 1; } else { co = 0; }
                } else {
                    if (dd > (0 as c_ulong)) { co = 1; } else { co = 0; }
                }
                v = dd;
            }
            recurse(opcode_t.SUB_CIO, n_values, 32, 32, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
            {
                var dd: c_ulong = (1 as c_ulong) - cic;
                if (ci != 0) {
                    if (dd >= (0 as c_ulong)) { co = 1; } else { co = 0; }
                } else {
                    if (dd > (0 as c_ulong)) { co = 1; } else { co = 0; }
                }
                v = dd;
            }
            recurse(opcode_t.SUB_CIO, n_values, 32, 31, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, (prune_flags.CY_JUST_SET as i32) | (prune_flags.CY_1 as i32));
            {
                var dd: c_ulong = ((0 as c_ulong) - (1 as c_ulong)) + cic;
                if (ci != 0) {
                    if (dd <= (0 as c_ulong)) { co = 1; } else { co = 0; }
                } else {
                    if (dd < (0 as c_ulong)) { co = 1; } else { co = 0; }
                }
                v = dd;
            }
            recurse(opcode_t.ADD_CIO, n_values, 32, 31, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
        }
    }
    if (allowed_cost > 1) {
        v = (32768 as c_ulong) * (65536 as c_ulong);
        co = ci;
        recurse(opcode_t.COPY, n_values, 30, 0, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
        v = (0 as c_ulong) - (1 as c_ulong);
        co = ci;
        recurse(opcode_t.COPY, n_values, 31, 0, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
        v = 1 as c_ulong;
        co = ci;
        recurse(opcode_t.COPY, n_values, 33, 0, v, 1, sequence, n_insns, values, n_values + 1, goal_value, allowed_cost, co, prune_hint & (~(prune_flags.CY_JUST_SET as i32)));
    }
}
