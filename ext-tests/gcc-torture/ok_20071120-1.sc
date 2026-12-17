// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20071120-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noreturn)) and static __inline__ are
// c-note: dropped; __builtin_malloc becomes malloc from cinclude
// c-note: <stdlib.h>; the (cond ? 0 : (vec_assert_fail(), 0)) guards
// c-note: become explicit ifs calling vec_assert_fail; the ternary
// c-note: deferred_access_stack ? &base : 0 picks are sequenced into
// c-note: locals; the unused gt_pch_rs_gc root table is dropped (its
// c-note: item-level initializer takes the address of a var global,
// c-note: which SafeC rejects with E401); global accesses and pointer
// c-note: field work are inside unsafe.
use libc = cinclude("stdlib.h");
struct GgcRootTab {
    base: ptr void,
}
struct DeferredAccessCheckGc {
}
struct DeferredAccess {
    deferred_access_checks: ptr DeferredAccessCheckGc,
    deferring_access_checks_kind: i32,
}
struct VecBase {
    num: c_uint,
    vec: [1]DeferredAccess,
}
struct VecGc {
    base: VecBase,
}
var deferred_access_stack: ptr VecGc = null;
var deferred_access_no_check: c_uint = 0 as c_uint;
extern "C" {
    fn abort() -> void;
}
fn vec_assert_fail() -> void {
    abort();
}
fn VEC_last(vec_: ptr VecBase) -> ptr DeferredAccess {
    unsafe {
        if (vec_ == null) {
            vec_assert_fail();
        }
        if ((*vec_).num == (0 as c_uint)) {
            vec_assert_fail();
        }
        return (&((*vec_).vec[(((*vec_).num - (1 as c_uint)) as usize)])) as ptr DeferredAccess;
    }
}
fn VEC_pop(vec_: ptr VecBase) -> void {
    unsafe {
        if ((*vec_).num == (0 as c_uint)) {
            vec_assert_fail();
        }
        (*vec_).num = (*vec_).num - (1 as c_uint);
    }
}
fn perform_access_checks(p: ptr DeferredAccessCheckGc) -> void {
    abort();
}
fn pop_to_parent_deferring_access_checks() -> void {
    unsafe {
        if (deferred_access_no_check != (0 as c_uint)) {
            deferred_access_no_check -= 1 as c_uint;
        } else {
            var checks: ptr DeferredAccessCheckGc = null;
            var ptrv: ptr DeferredAccess = null;
            var arg1: ptr VecBase = null;
            if (deferred_access_stack != null) {
                arg1 = (&((*deferred_access_stack).base)) as ptr VecBase;
            }
            var last1: ptr DeferredAccess = VEC_last(arg1);
            checks = (*last1).deferred_access_checks;
            var arg2: ptr VecBase = null;
            if (deferred_access_stack != null) {
                arg2 = (&((*deferred_access_stack).base)) as ptr VecBase;
            }
            VEC_pop(arg2);
            var arg3: ptr VecBase = null;
            if (deferred_access_stack != null) {
                arg3 = (&((*deferred_access_stack).base)) as ptr VecBase;
            }
            ptrv = VEC_last(arg3);
            if ((*ptrv).deferring_access_checks_kind == 0) {
                perform_access_checks(checks);
            }
        }
    }
}
fn main() -> i32 {
    unsafe {
        deferred_access_stack = libc.malloc(sizeof(VecGc) + sizeof(DeferredAccess) * (8 as usize)) as ptr VecGc;
        (*deferred_access_stack).base.num = 2 as c_uint;
        (*deferred_access_stack).base.vec[0].deferring_access_checks_kind = 1;
    }
    pop_to_parent_deferring_access_checks();
    return 0;
}
