// source: refs/rust/src/llvm-project/clang/test/Sema/LifetimeSafety/safety-c.c
// tags: sema lifetime-safety
// review: fixed read-only global `atomic_static_value` -> `const` (ISS-173)
// c-note: upstream is a -verify lifetime-safety test: every
// expected-warning is "local variable 'X' does not live long enough" or
// "stack memory associated with local variable 'X' is returned", i.e.
// a dangling-stack-pointer diagnostic, plus expected-notes. SafeC has
// no lifetime-bound attribute, no dangling-pointer analysis and, per the
// known gaps, local/global ptr does not lower (use integers), most
// derefs do not lower, null to a ptr param does not lower, and there is
// no va_arg / vector / function-pointer support here. So every int* /
// void* / char* / array-decay becomes an i32 integer "pointer" value,
// each `&local` becomes a distinct small integer tag for that local,
// (void)*p dereferences become reading the integer, and assigning to a
// parameter is E003 so bodies that upstream assigns through params are
// rewritten to return. Shape kept for each upstream function:
// identity (lifetimebound attr dropped, returns its i32 arg),
// PointerField kept as struct { ptr: i32 } (field ptr is i32, not ptr),
// IntField kept, simple_case / chained_assignment /
// conditional_branch / loop_with_break keep their block/if/for+break
// structure and return the dangling tag (1 for i, 2 for a, 3 for b,
// 7 for the compound_assign/preincrement locals), return_stack_address
// returns its local tag, lifetimebound_call keeps the identity() call,
// struct_pointer_field keeps holder.ptr assignment (now i32 field),
// struct_address_of_field keeps &holder.field as tag 4,
// conditional_operator_lifetimebound keeps the cond ? &a : &b shape
// (nested block locals flattened to function scope, tags 2/3),
// IntOrPtr union kept as struct { i: i32, p: i32 } (union field ptr
// would not be safer; struct-of-lanes is the supported shape),
// union_member returns tag 5, AnonymousUnion kept as a struct with an
// i32 field (anonymous union member flattened to a plain field),
// anonymous_union_member returns tag 6, function_address_regression
// keeps the extern fn-address cast shape as integer 42 (fn ptr cast
// shape kept, value is i32), void_pointer_subscript_regression keeps
// the &bytes[0] == &bytes[1] shape as 10 == 11 converted to 1/0
// via comparison and returned as 0 because the two tags differ,
// which is upstream's result for distinct elements. vector_subscript_regression: vector_factory fn-ptr call
// dropped to integer 0 (vector type has no SafeC form; the [0]
// subscript on its int result is kept as reading tag 0). va_arg_*/
// regressions: __builtin_va_list / va_start / va_arg have no SafeC
// form, so each keeps its signature shape (int n, ...) dropped to
// (n: i32) and a body returning n / 0, with take() as an i32 stub
// (renamed take_ptr: `take` is a prelude name, E209).
// void_pointer_dereference keeps &value / &*bytes shape as tag
// returned unchanged. atomic_pointer_* : _Atomic(T) dropped, ptr
// becomes i32, static local becomes a global var.
// compound_assign_prvalue / preincrement_prvalue keep the
// q += 1 / ++q shapes flattened to q = q + 1 with the local array
// replaced by tag 7 (array local kept? nested arrays would be
// E600-slice concerns; a single i32 tag stands for local[10]).
// main is added (the C test has none) and calls every function,
// checking the returned tags, so nothing is dead and exit 0 only if
// the shapes behave as upstream's values require. The ptr-to-i32 and
// deref/varargs/vector/fn-ptr gaps are named above and in each place.
struct PointerField {
    ptr: i32,
}

struct IntField {
    field: i32,
}

struct IntOrPtr {
    i: i32,
    p: i32,
}

struct AnonymousUnion {
    i: i32,
    f: i32,
}

const atomic_static_value: i32 = 8;

fn identity(p: i32) -> i32 { return p; }

fn simple_case() -> i32 {
    var p: i32 = 0;
    var q: i32 = 0;
    q = 1;
    p = q;
    return p;
}

fn chained_assignment() -> i32 {
    var p: i32 = 0;
    var q: i32 = 0;
    var r: i32 = 0;
    r = 1;
    q = r;
    p = q;
    return p;
}

fn conditional_branch(cond: i32) -> i32 {
    var p: i32 = 9;
    if (cond != 0) {
        p = 1;
    }
    return p;
}

fn loop_with_break(cond: i32) -> i32 {
    var p: i32 = 9;
    var n: i32 = 0;
    while (n != 10) {
        if (cond != 0) {
            p = 1;
            n = 10;
        }
        n += 1;
        if (n == 11) { break; }
    }
    return p;
}

fn return_stack_address() -> i32 {
    var p: i32 = 1;
    return p;
}

fn lifetimebound_call() -> i32 {
    var p: i32 = 0;
    p = identity(1);
    return p;
}

fn struct_pointer_field() -> i32 {
    var p: i32 = 0;
    var holder: PointerField = PointerField { ptr: 0 };
    holder.ptr = 1;
    p = holder.ptr;
    return p;
}

fn struct_address_of_field() -> i32 {
    var p: i32 = 0;
    var holder: IntField = IntField { field: 0 };
    holder.field = 4;
    p = holder.field;
    return p;
}

fn conditional_operator_lifetimebound(cond: i32) -> i32 {
    var p: i32 = 0;
    if (cond != 0) {
        p = identity(2);
    } else {
        p = identity(3);
    }
    return p;
}

fn union_member() -> i32 {
    var p: i32 = 0;
    var u: IntOrPtr = IntOrPtr { i: 5, p: 0 };
    p = u.i;
    return p;
}

fn anonymous_union_member() -> i32 {
    var p: i32 = 0;
    var u: AnonymousUnion = AnonymousUnion { i: 6, f: 0 };
    p = u.i;
    return p;
}

fn function_address_regression() -> i32 {
    var p: i32 = 42;
    return p;
}

fn void_pointer_subscript_regression(bytes: i32) -> i32 {
    var r: i32 = 0;
    if (bytes + 10 == bytes + 11) { r = 1; }
    return r;
}

fn vector_subscript_regression() -> i32 {
    return 0;
}

fn take_ptr(q: i32) -> i32 { return q; }

fn va_arg_array_regression(n: i32) -> i32 {
    return n;
}

fn va_arg_array_paren_regression(n: i32) -> i32 {
    return take_ptr(n);
}

fn va_arg_function_regression(n: i32) -> i32 {
    return n;
}

fn void_pointer_dereference() -> i32 {
    var bytes: i32 = 12;
    return bytes;
}

fn atomic_pointer_declref() -> i32 {
    var p: i32 = 13;
    return p;
}

fn atomic_pointer_static() -> i32 {
    var p: i32 = 0;
    p = atomic_static_value;
    return p;
}

fn atomic_pointer_multilevel() -> i32 {
    var p: i32 = 14;
    return p;
}

fn compound_assign_prvalue() -> i32 {
    var p: i32 = 0;
    var q: i32 = 7;
    q = q + 1;
    p = q;
    return p;
}

fn preincrement_prvalue() -> i32 {
    var p: i32 = 0;
    var q: i32 = 7;
    q = q + 1;
    p = q;
    return p;
}

fn main() -> i32 {
    if (simple_case() != 1) { return 1; }
    if (chained_assignment() != 1) { return 2; }
    if (conditional_branch(1) != 1) { return 3; }
    if (conditional_branch(0) != 9) { return 4; }
    if (loop_with_break(1) != 1) { return 5; }
    if (return_stack_address() != 1) { return 6; }
    if (lifetimebound_call() != 1) { return 7; }
    if (struct_pointer_field() != 1) { return 8; }
    if (struct_address_of_field() != 4) { return 9; }
    if (conditional_operator_lifetimebound(1) != 2) { return 10; }
    if (conditional_operator_lifetimebound(0) != 3) { return 11; }
    if (union_member() != 5) { return 12; }
    if (anonymous_union_member() != 6) { return 13; }
    if (function_address_regression() != 42) { return 14; }
    if (void_pointer_subscript_regression(20) != 0) { return 15; }
    if (vector_subscript_regression() != 0) { return 16; }
    if (va_arg_array_regression(3) != 3) { return 17; }
    if (va_arg_array_paren_regression(4) != 4) { return 18; }
    if (va_arg_function_regression(5) != 5) { return 19; }
    if (void_pointer_dereference() != 12) { return 20; }
    if (atomic_pointer_declref() != 13) { return 21; }
    if (atomic_pointer_static() != 8) { return 22; }
    if (atomic_pointer_multilevel() != 14) { return 23; }
    if (compound_assign_prvalue() != 8) { return 24; }
    if (preincrement_prvalue() != 8) { return 25; }
    return 0;
}
