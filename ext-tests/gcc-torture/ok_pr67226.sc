// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr67226.c
// tags: portable c89 needs-libc gcc-ext
// c-note: struct assembly_operand field type is renamed typ
// c-note: (type is reserved) and the struct is AssemblyOperand;
// c-note: globals to_input/from_input are renamed gto/gfrom and
// c-note: accessed in unsafe (copied to locals for the calls);
// c-note: noinline/noclone attributes dropped; abort from extern.
extern "C" {
    fn abort() -> void;
}
struct AssemblyOperand { typ: i32, value: i32, symtype: i32, symflags: i32, marker: i32 }
var gto: AssemblyOperand = AssemblyOperand { typ: 0, value: 0, symtype: 0, symflags: 0, marker: 0 };
var gfrom: AssemblyOperand = AssemblyOperand { typ: 0, value: 0, symtype: 0, symflags: 0, marker: 0 };
fn assemblez_1(internal_number: i32, o1: AssemblyOperand) -> void {
    var ft: i32 = 0;
    unsafe {
        ft = gfrom.typ;
    }
    if (o1.typ != ft) {
        abort();
    }
}
fn t0(to: AssemblyOperand, from: AssemblyOperand) -> void {
    if (to.value == 0) {
        assemblez_1(32, from);
    } else {
        abort();
    }
}
fn main() -> i32 {
    var toloc: AssemblyOperand = AssemblyOperand { typ: 0, value: 0, symtype: 0, symflags: 0, marker: 0 };
    var fromloc: AssemblyOperand = AssemblyOperand { typ: 0, value: 0, symtype: 0, symflags: 0, marker: 0 };
    unsafe {
        gto.value = 0;
        gto.typ = 1;
        gto.symtype = 2;
        gto.symflags = 3;
        gto.marker = 4;
        gfrom.value = 5;
        gfrom.typ = 6;
        gfrom.symtype = 7;
        gfrom.symflags = 8;
        gfrom.marker = 9;
        toloc = gto;
        fromloc = gfrom;
    }
    t0(toloc, fromloc);
    return 0;
}
