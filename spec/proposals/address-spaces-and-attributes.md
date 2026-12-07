# Proposal: Reserve Room for Address Spaces, Function Attributes and New Primitive Names

Status: **Proposed (reservations only; nothing here adds a feature)**
Affects: `spec/language.md` §4.2 (pointer constructors), §13.1 (prelude names, E209), Q111 (pragma placement), `spec/comptime-requirements.md` (B2 not pursued).
Why now: these items are cheap to *reserve* and expensive to *retrofit*. A reservation is a sentence in the spec and a few entries in the compiler's name tables. The features themselves can wait.

## 1. Address spaces on pointer types (GPU, embedded, segmented memory)

`comptime-requirements.md` rejects writing kernels in SafeC (B2) and that decision stands. The question is only whether the pointer constructors can *later* carry an address space without breaking existing programs.

Today `ref(a, T)`, `mut(a, T)`, `ptr(T)` and `slice(a, T)` have a fixed shape. A GPU or Harvard-architecture target needs `global`, `shared`, `constant` and `private` spaces, which are part of the pointer type (a `shared` pointer cannot be cast to a `global` one).

Reservation:
- State in §4.2 that the pointer constructors may gain one optional trailing *space* argument in a later version (`ptr(T, space)`), and that the absent argument means the default space. A program written without it keeps its meaning forever.
- Reserve the prelude names `global`, `shared`, `constant`, `private`, `space`.
- State that representation of a pointer is a target property (§4.2 says "owned and borrowed pointers have the same representation as the raw pointer they wrap"; keep that wording, but add "in the default space").

Cost now: two sentences and five reserved names. Cost later without it: either a second set of pointer constructors or a breaking change.

## 2. Function and item attributes

Pragmas are the existing mechanism (Q111: a directive with fixed placement, item pragma immediately before the item). Reserve, and specify when the first user appears, these names and their *lowering family*:

| Pragma | Purpose | C lowering | Rule 5 status |
|---|---|---|---|
| `inline`, `noinline`, `cold`, `hot` | optimisation hints | `static inline` (C99), GCC/Clang attributes | `inline` is C99; the rest are hints, listed |
| `section("name")` | place in a linker section | `__attribute__((section))` | target extension, listed |
| `naked` | function with only `asm` body | `__attribute__((naked))` | target extension, listed, body restricted to `asm` |
| `interrupt`, `interrupt(kind)` | ISR entry | per-target attribute | target extension |
| `target_features("...")` | ISA features (see `simd-vector-types.md`) | `__attribute__((target))` | target extension |
| `weak`, `used`, `no_mangle` | linking | attributes; `no_mangle` is already `pub extern "C" fn` | listed |
| `fp(...)`, `no_restrict` | see the floating-point and restrict proposals | driver flags | listed |

Rules to state once, so they hold for every future attribute:
1. An attribute that cannot be lowered on the selected C compiler family is an **error**, not a warning, unless it is a hint (`cold`, `hot`).
2. Every use of a target-extension attribute is listed in the build report (as `asm` and `packed` already are).
3. Attributes never change the *meaning* of safe code, only layout, placement, and optimisation.

## 3. Primitive and prelude names

E209 makes a user item with a prelude name an error, so a new prelude name is a breaking change for any program that already used it. Reserve now (a list in §13.1, "reserved for future prelude use"; the compiler rejects them as user item names with a distinct error code, E209 sub-case, so the message says *reserved*, not *conflicts*):

- types: `f16`, `bf16`, `i128`, `u128`, `vec`, `mask`, `half`
- constructors and builtins: `simd`, `lane`, `shuffle`, `select`, `held` (see the tensor proposal: `Held`), `restrict`
- space names: `global`, `shared`, `constant`, `private`, `space`
- pragma names: `inline`, `noinline`, `cold`, `hot`, `section`, `naked`, `interrupt`, `target_features`, `weak`, `used`, `fp`, `no_restrict`, `vectorize`

The cost is that users lose a few identifiers. `shared`, `global` and `select` are the likely collisions; if that is too high a price, reserve them only as *pragma and type-position* names, since a position-restricted reservation (as `exists` and `forall` already are, language line 99) breaks nobody.

## 4. Primitive-type representation: `f16`, `bf16`, `i128`

If added later, their C lowering depends on the compiler (`_Float16`, `__int128`, or a struct with library arithmetic). Decide the *policy* now: a primitive without a C99 lowering is available only when the target description names a lowering; otherwise it is an error E4xx naming the missing capability, never silently emulated. This is the same capability mechanism as `c_setjmp` (Q172), so no new design is needed, only the commitment.

## 5. What is deliberately *not* proposed

- A GPU backend, kernel language, workgroup builtins, or barriers. B1 (foreign kernels, `embed`, `fn @` host stubs) remains the route (`comptime-requirements.md` §4.2).
- Any change to rule 5. Every item above is either C99, a capability-gated extension listed in the build report, or a reservation.

## Acceptance

- `spec/language.md` §4.2, §13.1 and Q111 carry the reservation sentences above.
- The compiler's reserved-name table (M1 lexer/resolver) includes them, with a test that a user item named `f16` is E209 "reserved".
