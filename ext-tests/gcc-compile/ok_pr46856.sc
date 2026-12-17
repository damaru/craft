// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr46856.c
// tags: portable c99
// c-note: the var global heap and struct heap share a name in C; the
// c-note: global is renamed heap_glob (SafeC shares one namespace for
// c-note: tags and values). The ternary base pointer and *fld are
// c-note: sequenced through temps inside unsafe, and ix is recomputed
// c-note: for the second access as in C. ix is defined before use
// c-note: (it is static in C). The _num field is renamed num_u.
struct data {
    prio: i32,
    status: c_schar
}
struct base {
    num_u: c_uint,
    vec: [10]data
}
struct heap {
    base: base
}
var heap_glob: ptr heap = null;
fn ix(basep: ptr base, i: c_uint) -> ptr data {
    var r: ptr data = null;
    unsafe {
        r = (&(*basep).vec[i as usize]) as ptr data;
    }
    return r;
}
fn increase_insn_priority(fld: ptr i32, amount: i32) -> void {
    var bptr: ptr base = null;
    var fv: i32 = 0;
    unsafe {
        var h: ptr heap = heap_glob;
        if (h != null) {
            bptr = (&(*h).base) as ptr base;
        }
        fv = *fld;
    }
    var dp: ptr data = ix(bptr, fv as c_uint);
    var st: c_schar = 0;
    unsafe {
        st = (*dp).status;
    }
    if (st > 0) {
        var dp2: ptr data = ix(bptr, fv as c_uint);
        unsafe {
            (*dp2).prio = (*dp2).prio + amount;
        }
    }
}
