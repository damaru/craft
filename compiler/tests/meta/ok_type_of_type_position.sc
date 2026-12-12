// xfail: unreachable today -- spec/lib/meta.md §5.9 says a type_of result is
// usable "wherever a compile-time `type` is" and that "printing one is
// type_name", but the argument of type_name is a HirTy position, so a call
// written there is not a type: the evaluator rejects the nested call
// ("E601: expression kind 0 is not supported in compile-time code yet") and
// the typer rejects 'type_of' as a type name ("E308: 'type_of' is not a
// type").  type_of's result must be bound first, inside the `fn @` body:
//   const U: type = m.type_of(e);  ... m.type_name(U) ...
// The same gap affects every type-valued compile-time query (underlying_of,
// a top-level const of type `type`), and closing it needs a new HirTy kind in
// src/sema/hir.h, outside ISS-147's src/ct + std/ edit budget.  The working
// idiom is tests/meta/ok_g_type_of.sc: bind the const, then pass the value.
use m = include("../../std/meta.sc");

var G: i32 = 3;

m.static_assert(m.type_name(m.type_of(G)) == "i32", "print a type_of result");

fn main() -> i32 { return 0; }
