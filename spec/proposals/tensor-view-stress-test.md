# Proposal: Tensor Views as a Stress Test of the Borrow and Generics Design

Status: **Adopted and applied (Q205), 2026-12-07**
Sketch: `spec/examples/tensor.sc` (illustrative, not compiled, like `map.sc`).
Affects: `spec/generics.md` §2 (lifetime parameters on structs), `spec/borrow-checker.md` §10.6, `spec/lib/slice.md` (L-slice-5), `spec/concurrency.md` (`Send`).

## Purpose

If the design cannot express a strided, N-dimensional, *exclusive* view over borrowed memory, then no NumPy- or PyTorch-style library is possible without a new built-in constructor. That would be an architectural change, so it is worth finding out while the compiler has only its base layer (milestones M0 to M1).

The test is the one that shapes everything else:
- shared and exclusive views over one buffer, rank as a const parameter;
- transposes, slices, broadcasts as views (strides, offset, no copy);
- *disjoint exclusive views of one buffer*, the tensor form of `split_at_mut`;
- those views sent to parallel tasks;
- rank-changing operations (`select` drops an axis).

## What the sketch shows

| Need | Verdict from the current spec |
|---|---|
| `TensorView(a, T, const R)` with `[R]usize` dims and strides | **Works.** Struct lifetime and const parameters exist (`generics.md` §1, §2); `[R]usize` with `R` a const parameter is allowed by Q83. |
| `t[[i, j]]` indexing, `Index(T, [R]usize, T)` | **Works.** `K` may be any type; the four requirements of §7.1 give get, get-ref, get-mut and set. |
| Shared views, transpose, broadcast (stride 0) | **Works.** A shared view is `Copy`; no ownership is involved. |
| Owned `Tensor(T, R)` and `view()` / `view_mut()` | **Works.** `Vec(T)` plus the shape arrays; `view` returns a view tied to `self` by an explicit lifetime. |
| Exclusive view that coexists with a sibling over disjoint elements | **Needs a decision (GAP 1, GAP 4).** See below. |
| Sending exclusive views to tasks | **Works with `unsafe satisfy Send` (GAP 2).** Same pattern as `Mutex`. |
| Rank-changing types such as `TensorView(a, T, R - 1)` | **Unverified (GAP 3).** |
| `chunks_mut`-style parallel iteration | **Missing.** `slice.chunks_mut` is deferred (L-slice-5). |
| `restrict` on two exclusive views of one buffer | **Sound.** `restrict` concerns the accessed elements, not address ranges. |

## The real finding (GAP 1 and GAP 4)

`split_at_mut` works because the two halves are *contiguous ranges*, so each half is a genuine `slice_mut(a, T)` over its own range. A tensor split along an inner axis is not contiguous. Each part is an interleaved set of elements spread across the whole buffer.

An exclusive view therefore cannot hold a `slice_mut(a, T)` of its elements: the hull of one half contains the other half's elements. It must hold the raw base pointer, and then:

1. **The lifetime parameter `a` has no borrow field to attach to.** Today a struct's lifetime must appear in a borrow field (`generics.md` §2: "every borrow field's lifetime must appear in the declaration's parameter list"); the converse, a lifetime parameter that no field uses, is not specified (is it an error? what variance?). The type needs to say "this value holds the exclusive right to some elements of `a`" without a field of borrow type.
2. **Producing two views from one needs a bitwise copy of a `mut`-bearing struct** inside `unsafe`, then an invariant stated in the library: the two views are disjoint. This is precisely the `slice.md` argument for `split_at_mut` (`lib/slice.md` "Safety"), and it is acceptable. But the type of the copy must not be `Copy` in safe code (it contains `mut`-like authority).

This is **not** an architectural blocker: the language already trusts `unsafe` library code with this argument for `split_at_mut`. It is a **missing small feature**: a way to write a lifetime-carrying, zero-cost marker.

## Proposed resolution

1. **Phantom borrow marker.** Add a prelude type `Held(a: lifetime, T: type)`: zero data, not `Copy`, behaves for lifetime and variance as `mut(a, T)`, and lowers to nothing (omitted from the C struct, or one dummy `char` where C99 forbids empty structs, §4.3 lowering). A struct with a `Held(a, T)` field satisfies the "lifetime must be used" rule and is borrowed-for-`a` for the checker. Alternative considered: a struct pragma `pragma(holds(a))`; rejected, a type is more composable.
2. **`slice_mut` from raw parts is `unsafe` and documented** (it likely already is); add a **range-disjointness contract** wording to `spec/memory.md` §3 so tensor libraries cite one rule.
3. **Specify unused lifetime parameters** (`generics.md` §2): error E-new "lifetime parameter `a` is not used by any field" unless a `Held` field uses it. Better a clear error than silent bivariance.
4. **Verify arithmetic in type arguments (GAP 3).** Write a conformance test: `fn f(const R: u64)(x: TensorView(a, T, R)) -> TensorView(a, T, R - 1)`. If Q83 and G.5 do not accept `R - 1`, extend Q83 to say that integer `+ - * / %` over const parameters is a constant expression in type arguments, with equality of two such expressions decided by normalisation (G.5.5). Without it, rank-polymorphic reductions are limited to hand-written `R = 1, 2, 3, 4` instantiations, which is a usability gap, not a soundness one.
5. **Add `chunks_mut` and `split_at_mut`-style `par_chunks`** to the slice library (promote L-slice-5): it is a library function with the same unsafe argument as `split_at_mut`, and a task-per-chunk loop over `scope` is the way data parallelism is written.

## What this does not change

- No new built-in type constructor is required; user types cannot change ownership (language §4.2) and nothing in the sketch needs to.
- `Dyn` or an enum of element types covers runtime-typed arrays (`ndarray` with `dtype`); the sketch is statically typed.
- Dataframes: a `Table` is `Vec` of columns, each `enum Column { F64(Vec(f64)), I64(Vec(i64)), Str(Vec(String)) }`, or macro-generated typed columns; the 1-D `TensorView` is the column view. No finding blocks it.

## Acceptance

- The sketch in `spec/examples/tensor.sc` is revised so each [GAP n] is either resolved by the spec text or removed.
- Once the front end (M1) and checker (M5) exist, the sketch becomes a test under `compiler/tests/`, and `scale_rows` must compile without `unsafe` outside the library.
