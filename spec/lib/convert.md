# std/convert: value-conversion requirements (`From`, `TryFrom`)

Tier: 1 (no allocator)
Depends on: none beyond the prelude (`Result`)
Replaces: ad-hoc `from_*`/`to_*` conversion naming

## Purpose and scope

`std/convert` declares the two standard value-conversion requirements used by
library and application code. It does not provide blanket conversions between
primitive types; a type satisfies them explicitly in its own unit (or in the
requirement's unit for primitives). `?` consults `From(E, F)` after the
prelude `ErrFrom(E, F)` misses (`spec/errors.md` §2.2).

## Import

```
use convert = include(std/convert.craft);
```

After the import: `convert.From`, `convert.TryFrom`.

## Types

None.

## Requirements

```
pub requirement From(T: type, U: type) {
    fn from(v: U) -> T;
}

pub requirement TryFrom(T: type, U: type, out E: type) {
    fn try_from(v: U) -> Result(T, E);
}
```

- `From(T, U)`: `from(v: U) -> T` is an infallible conversion. `T` and `U`
  are inputs; there is no output parameter. A satisfaction is written where
  the orphan rule allows it (`spec/rules.md` §H.3), normally in the unit that
  declares `T` (or `U`).
- `TryFrom(T, U, out E)`: `try_from(v: U) -> Result(T, E)` is a fallible
  conversion. The inputs are `T` and `U`; `E` is the unique output determined
  by them (`spec/generics.md` §1, `rules.md` §H.2). `E` is inferred at calls
  and from the unique satisfaction once `T` and `U` are known.
- `From` and `ErrFrom` are independent requirements. `?` uses `ErrFrom` when
  present and otherwise falls back to `From`; no blanket satisfaction bridges
  them because it would overlap every concrete `ErrFrom` satisfaction under
  coherence.

## Functions and methods

None. Requirement operations are invoked through a `where` constraint or a
qualified path (`From.from(v)`, `TryFrom.try_from(v)`); calls on concrete
types in ordinary code dispatch through the constraint in scope.

## Errors

No error type. Misuse diagnostics are E505 when a required satisfaction is
absent (including a missing `where` constraint for a requirement operation)
and E507 when a satisfaction is written outside the allowed unit.

## Safety

None; conversions are ordinary safe functions.

## C lowering and platform

Requirements and their operations lower to static calls to the bound function
of the unique satisfaction (no vtable). `TryFrom` returns the prelude
`Result(T, E)`, which lowers as an ordinary tagged union. Available on all
targets, including freestanding.

## Examples

```
use convert = include(std/convert.craft);

struct AppErr { code: i32 }
struct LibErr { n: i32 }

fn lib_to_app(e: LibErr) -> AppErr { return AppErr { code: e.n }; }
satisfy convert.From(AppErr, LibErr) { const from = lib_to_app; }

fn ask() -> Result(i32, LibErr) { return Result.Err(LibErr { n: 4 }); }
fn run() -> Result(i32, AppErr) {
    const v = ask()?;                       // ? uses From(LibErr -> AppErr)
    return Result.Ok(v);
}
```
