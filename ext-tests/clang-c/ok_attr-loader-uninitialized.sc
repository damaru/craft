// source: refs/rust/src/llvm-project/clang/test/Sema/attr-loader-uninitialized.c
// tags: sema
// review: fixed E401 migration: 11 read-only globals `good`, `local_ok`, `hidden_ok`, ... (+8 more) became const
// c-note: upstream expects errors for extern with loader_uninitialized,
// with an argument, with an initializer, on a redeclaration after a
// definition, and on an incomplete type. SafeC has no loader_uninitialized
// or visibility attribute and no extern variables, so all attributes are
// dropped and only the well-formed declarations are kept, each as a plain
// item-level var: good, local_ok, hidden_ok, can_still_be_const (a const
// item), noargs, init_rejected (its initializer 42 kept, the attribute
// that forbids it dropped), declaration_then_uninit_ok,
// definition_then_uninit_rejected, tentative_repeated_ok,
// private_extern_can_be_initialised,
// therefore_uninit_private_extern_ok and
// initialized_private_extern_rejected (its initializer 5 kept). The
// extern cases (external_rejected, incomplete_external_rejected,
// extern_hidden) and the incomplete-struct case (incomplete) have no
// SafeC form and are omitted. main is added for the run-mode area; the
// C test is -fsyntax-only and has no main.
const good: i32 = 0;

const local_ok: i32 = 0;

const hidden_ok: i32 = 0;

const can_still_be_const: i32 = 0;

const noargs: i32 = 0;

const init_rejected: i32 = 42;

const declaration_then_uninit_ok: i32 = 0;

const definition_then_uninit_rejected: i32 = 0;

const tentative_repeated_ok: i32 = 0;

const private_extern_can_be_initialised: i32 = 10;

const therefore_uninit_private_extern_ok: i32 = 0;

const initialized_private_extern_rejected: i32 = 5;

fn main() -> i32 {
    return good + local_ok + hidden_ok + can_still_be_const + noargs
        + init_rejected + declaration_then_uninit_ok
        + definition_then_uninit_rejected + tentative_repeated_ok
        + private_extern_can_be_initialised
        + therefore_uninit_private_extern_ok
        + initialized_private_extern_rejected - 57;
}
