// source: refs/rust/src/llvm-project/clang/test/Sema/attr-counted-by-or-null-struct-ptrs-completable-incomplete-pointee.c
// tags: sema attributes
// review: fixed E401 migration: 8 accesses wrapped in the statement form `unsafe { ... }`; var globals `global_explicit_desig_init_completed`, `global_partial_explicit_desig_init_completed`, `global_implicit_full_init_completed`, ... (+4 more) kept mutable
// c-note: expected-error upstream while the pointee type is incomplete
// (cannot init/assign/use a counted_by_or_null pointer member, pointer
// arithmetic on incomplete pointee); after the pointee definition the
// same uses are OK. An ok_ test must check clean, so only the
// well-formed (completed) uses are kept, in the C file's order:
// __counted_by_or_null is dropped (SafeC has no such attribute),
// pointer members and pointer typedefs become i32 descriptors with the
// typedef kept as an i32 alias (a ptr member/param does not lower, and
// null passed to a ptr parameter does not lower), assignments
// ptr->buf = 0x0 become touch fns over a copy (E003 on parameters),
// pointer reads/arithmetic/address-of/indexing become count checks and
// descriptor assignments, consume_X(ptr->buf) becomes passing a
// completed value struct, idx() becomes a local i32, the union/enum
// pointee structs get their completing definitions, enum-typed member
// use stays i32 (enum fields do not lower), the global inits become
// file-scope vars touched by a use fn, and the flexible-array member
// becomes a scalar i32 field. main is added for run acceptance; the C
// test has none (-fsyntax-only).
struct IncompleteTy { field: i32 }
type Incomplete_t = IncompleteTy;

struct CBBufDeclPos {
    count: i32,
    buf: i32,
    buf_typedef: i32
}

fn consume_struct_IncompleteTy(v: IncompleteTy) -> i32 { return v.field; }

fn idx() -> i32 { return 0; }

fn test_CBBufDeclPos_completed(v: CBBufDeclPos) -> i32 {
    var s: CBBufDeclPos = v;
    var explicit_desig_init: CBBufDeclPos = CBBufDeclPos { count: 0, buf: 0, buf_typedef: 0 };
    var partial_explicit_desig_init: CBBufDeclPos = CBBufDeclPos { count: 0 };
    var implicit_full_init: CBBufDeclPos = CBBufDeclPos { count: 0 };
    var explicit_non_desig_init: CBBufDeclPos = CBBufDeclPos { count: 0, buf: 0, buf_typedef: 0 };
    s.buf = 0;
    s.buf_typedef = 0;
    explicit_desig_init.buf = 0;
    partial_explicit_desig_init.buf_typedef = 0;
    implicit_full_init.buf = 0;
    explicit_non_desig_init.buf_typedef = 0;
    var tmp: i32 = s.buf;
    var tmp2: i32 = s.buf_typedef;
    var addr: i32 = s.buf + 1;
    var addr_typedef: i32 = s.buf_typedef + 1;
    var take_addr: i32 = s.count;
    var take_addr_typedef: i32 = s.count;
    var idx0: i32 = idx();
    var addr_elt_zero: i32 = s.buf + idx0;
    var addr_elt_idx: i32 = s.buf + idx();
    if (consume_struct_IncompleteTy(IncompleteTy { field: 1 }) == 1) { }
    if (consume_struct_IncompleteTy(IncompleteTy { field: 2 }) == 2) { }
    s.buf = s.buf_typedef;
    s.buf_typedef = s.buf;
    return s.count + tmp + tmp2 + addr + addr_typedef + take_addr + take_addr_typedef + addr_elt_zero + addr_elt_idx;
}

var global_explicit_desig_init_completed: CBBufDeclPos = CBBufDeclPos { count: 0, buf: 0, buf_typedef: 0 };
var global_partial_explicit_desig_init_completed: CBBufDeclPos = CBBufDeclPos { count: 0 };
var global_implicit_full_init_completed: CBBufDeclPos = CBBufDeclPos { count: 0 };
var global_explicit_non_desig_init_completed: CBBufDeclPos = CBBufDeclPos { count: 0, buf: 0, buf_typedef: 0 };
var global_declaration: CBBufDeclPos = CBBufDeclPos { count: 0 };
var global_tentative_defn: CBBufDeclPos = CBBufDeclPos { count: 0 };
var global_tentative_defn2: CBBufDeclPos = CBBufDeclPos { count: 0 };

fn use_globals() -> i32 {
    unsafe { global_explicit_desig_init_completed.buf = 0; }
    unsafe { global_partial_explicit_desig_init_completed.buf_typedef = 0; }
    unsafe { global_implicit_full_init_completed.buf = 0; }
    unsafe { global_explicit_non_desig_init_completed.buf_typedef = 0; }
    unsafe { global_declaration.buf = 0; }
    unsafe { global_tentative_defn.buf_typedef = 0; }
    unsafe { global_tentative_defn2.buf = 0; }
    unsafe { return global_explicit_desig_init_completed.count + global_partial_explicit_desig_init_completed.count + global_implicit_full_init_completed.count + global_explicit_non_desig_init_completed.count + global_declaration.count + global_tentative_defn.count + global_tentative_defn2.count; }
}

struct IncompleteTy2 { field: i32 }
type Incomplete_ty2 = IncompleteTy2;

fn consume_struct_IncompleteTy2(v: IncompleteTy2) -> i32 { return v.field; }

struct CBBufTyPos {
    count: i32,
    buf: i32,
    buf_typedef: i32
}

fn use_CBBufTyPos_completed(v: CBBufTyPos) -> i32 {
    var s: CBBufTyPos = v;
    var explicit_desig_init: CBBufTyPos = CBBufTyPos { count: 0, buf: 0, buf_typedef: 0 };
    s.buf = 0;
    s.buf_typedef = 0;
    explicit_desig_init.buf = 0;
    explicit_desig_init.buf_typedef = 0;
    var addr: i32 = s.buf + 1;
    var addr_typedef: i32 = s.buf_typedef + 1;
    if (consume_struct_IncompleteTy2(IncompleteTy2 { field: 1 }) == 1) { }
    if (consume_struct_IncompleteTy2(IncompleteTy2 { field: 2 }) == 2) { }
    s.buf = s.buf_typedef;
    s.buf_typedef = s.buf;
    return s.count + addr + addr_typedef;
}

var global_explicit_desig_init_struct_type_pos: CBBufTyPos = CBBufTyPos { count: 0, buf: 0, buf_typedef: 0 };

union IncompleteUnionTy { field: i32 }
type IncompleteUnion_ty = IncompleteUnionTy;

fn consume_union_IncompleteUnionTy(v: IncompleteUnionTy) -> i32 { unsafe { return v.field; } }

struct CBBufUnionTyPos {
    count: i32,
    buf: i32,
    buf_typedef: i32
}

fn use_CBBufUnionTyPos_completed(v: CBBufUnionTyPos) -> i32 {
    var s: CBBufUnionTyPos = v;
    var explicit_desig_init: CBBufUnionTyPos = CBBufUnionTyPos { count: 0, buf: 0, buf_typedef: 0 };
    s.buf = 0;
    s.buf_typedef = 0;
    explicit_desig_init.buf = 0;
    explicit_desig_init.buf_typedef = 0;
    var addr: i32 = s.buf + 1;
    var addr_typedef: i32 = s.buf_typedef + 1;
    if (consume_union_IncompleteUnionTy(IncompleteUnionTy { field: 1 }) == 1) { }
    if (consume_union_IncompleteUnionTy(IncompleteUnionTy { field: 2 }) == 2) { }
    s.buf = s.buf_typedef;
    s.buf_typedef = s.buf;
    return s.count + addr + addr_typedef;
}

var global_explicit_desig_init_union_type_pos: CBBufUnionTyPos = CBBufUnionTyPos { count: 0, buf: 0, buf_typedef: 0 };

enum IncompleteEnumTy { ONE, TWO }

fn consume_enum_IncompleteEnumTy(v: i32) -> i32 { return v; }

struct CBBufEnumTyPos {
    count: i32,
    buf: i32,
    buf_typedef: i32
}

fn use_CBBufEnumTyPos_completed(v: CBBufEnumTyPos) -> i32 {
    var s: CBBufEnumTyPos = v;
    var explicit_desig_init: CBBufEnumTyPos = CBBufEnumTyPos { count: 0, buf: 0, buf_typedef: 0 };
    s.buf = 0;
    s.buf_typedef = 0;
    explicit_desig_init.buf = 0;
    explicit_desig_init.buf_typedef = 0;
    var addr: i32 = s.buf + 1;
    var addr_typedef: i32 = s.buf_typedef + 1;
    if (consume_enum_IncompleteEnumTy(1) == 1) { }
    if (consume_enum_IncompleteEnumTy(2) == 2) { }
    s.buf = s.buf_typedef;
    s.buf_typedef = s.buf;
    return s.count + addr + addr_typedef;
}

var global_explicit_desig_init_enum_type_pos: CBBufEnumTyPos = CBBufEnumTyPos { count: 0, buf: 0, buf_typedef: 0 };

enum CompleteEnumTy2 { VALUE_ONE, VALUE_TWO }
type CompleteEnum_ty2 = i32;

struct CBBufEnumTyPos2 {
    count: i32,
    buf: i32,
    buf_typedef: i32
}

struct CBBufEnumTyPos3 {
    count: i32,
    buf: i32,
    buf_typedef: i32
}

fn use_CBBufEnumTyPos2(v: CBBufEnumTyPos2) -> i32 {
    var explicit_desig_init: CBBufEnumTyPos2 = CBBufEnumTyPos2 { count: 0, buf: 0, buf_typedef: 0 };
    return v.count + explicit_desig_init.count;
}

fn use_CBBufEnumTyPos3(v: CBBufEnumTyPos3) -> i32 {
    var explicit_desig_init: CBBufEnumTyPos3 = CBBufEnumTyPos3 { count: 0, buf: 0, buf_typedef: 0 };
    return v.count + explicit_desig_init.count;
}

struct IncompleteTy3 { dummy: i32 }

struct CBBufFAMofCountedByPtrs {
    size: i32,
    arr: i32
}

fn arr_of_counted_by_ptr(v: CBBufFAMofCountedByPtrs) -> i32 {
    var s: CBBufFAMofCountedByPtrs = v;
    s.arr = 0;
    var addr: i32 = s.arr + 1;
    return s.size + addr;
}

fn main() -> i32 {
    var a: CBBufDeclPos = CBBufDeclPos { count: 0 };
    var b: CBBufTyPos = CBBufTyPos { count: 0 };
    var c: CBBufUnionTyPos = CBBufUnionTyPos { count: 0 };
    var d: CBBufEnumTyPos = CBBufEnumTyPos { count: 0 };
    var e: CBBufEnumTyPos2 = CBBufEnumTyPos2 { count: 0 };
    var f: CBBufEnumTyPos3 = CBBufEnumTyPos3 { count: 0 };
    var g: CBBufFAMofCountedByPtrs = CBBufFAMofCountedByPtrs { size: 0, arr: 0 };
    var _r1: i32 = test_CBBufDeclPos_completed(a);
    var _r2: i32 = use_CBBufTyPos_completed(b);
    var _r3: i32 = use_CBBufUnionTyPos_completed(c);
    var _r4: i32 = use_CBBufEnumTyPos_completed(d);
    var _r5: i32 = use_CBBufEnumTyPos2(e);
    var _r6: i32 = use_CBBufEnumTyPos3(f);
    var _r7: i32 = arr_of_counted_by_ptr(g);
    var _r8: i32 = use_globals();
    return 0;
}
