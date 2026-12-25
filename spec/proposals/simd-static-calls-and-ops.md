# Proposal: Static `vec(T, N)` Calls and Extended Portable SIMD Operations

Status: **Draft proposal** (not adopted).
Amends/relates: `spec/language.md` §4.6 (SIMD vectors), `spec/grammar.md` §2.8, `compiler/src/sema/vec_ops.c`, `compiler/src/sir/intrin.c`, `compiler/src/lower/intrin_vec.c`.
Motivation: Craft's `vec(T, N)` SIMD type already delivers strong CPU performance (`examples/llm/llm.craft` is 1.62× faster than `llm.c`), but currently requires declaring a dummy local (`var z: vec(f32, 8); z.load(...)`, `z.splat(0.0)`) to invoke vector constructors, and lacks essential ML/HPC operations (`fma`, `min`, `max`, `reduce_add`, `reduce_max`, `select`, `to_array`/`from_array`).

---

## 1. Static Type-Level Calls on `vec(T, N)`

Allow calling vector constructors and memory operations directly on the `vec(T, N)` type expression without a dummy value receiver:

```craft
// Before:
var z: vec(f32, 8);
var acc: vec(f32, 8) = z.splat(0.0);
const a: vec(f32, 8) = z.load(w, off);
z.store(^out, off, acc);

// After:
var acc: vec(f32, 8) = vec(f32, 8).splat(0.0);
const a: vec(f32, 8) = vec(f32, 8).load(w, off);
acc.store(^out, off);
```

### Type-Level Static Operations
| Call | Signature | Semantics |
|---|---|---|
| `vec(T, N).zero()` | `-> vec(T, N)` | All-zero lane vector |
| `vec(T, N).splat(x)` | `(x: T) -> vec(T, N)` | Broadcast `x` to all `N` lanes |
| `vec(T, N).load(s, off)` | `(s: []T, off: usize) -> vec(T, N)` | Single range-checked load of `s[off..off+N]` |
| `vec(T, N).from_array(a)` | `(a: [N]T) -> vec(T, N)` | Construct vector from fixed array |

Existing instance syntax (`v.store(^dst, off)`) remains supported; `z.load` / `z.splat` can remain as aliases or be deprecated cleanly.

---

## 2. Extended Portable SIMD Operations

### 2.1 Arithmetic & FMA (Float & Int Lanes)
| Method | Lanes | Semantics |
|---|---|---|
| `a.fma(b, c)` | `f32`, `f64` | Fused multiply-add `a * b + c` (single rounding where hardware FMA is available, `fmaf`/`fma` fallback) |
| `a.min(b)` / `a.max(b)` | int, float | Lane-wise minimum / maximum |
| `a.abs()` | signed int, float | Lane-wise absolute value |
| `a.sqrt()` | `f32`, `f64` | Lane-wise square root |
| `a.clamp(lo, hi)` | int, float | Lane-wise clamp |

### 2.2 Horizontal Reductions
| Method | Return | Semantics |
|---|---|---|
| `v.reduce_add()` | `T` | Sum of all `N` lanes (deterministic left-to-right tree order for floats) |
| `v.reduce_min()` | `T` | Minimum across all `N` lanes |
| `v.reduce_max()` | `T` | Maximum across all `N` lanes |

### 2.3 Conversions & Lane Selection
| Method | Signature | Semantics |
|---|---|---|
| `v.to_array()` | `-> [N]T` | Extract lanes as a fixed `[N]T` array |
| `v.select(mask, other)` | `(mask: vec(bool, N), other: vec(T, N)) -> vec(T, N)` | Per-lane conditional select (`mask[i] ? v[i] : other[i]`) |

---

## 3. C99 Lowering & Determinism
- `vec(T, N).load` / `.store` emit a **single** bounds check (`off + N <= s.len`) per vector, preserving Craft's memory safety with zero per-lane check overhead.
- `fma`: lowers to `fmaf`/`fma` per lane (which GCC/Clang auto-vectorize to `vfmadd231ps`/`fmla` under `-O2 -march=native` or target features) or compiler vector intrinsics when available.
- `reduce_add` / `reduce_min` / `reduce_max`: lower to deterministic pairwise reduction trees so results are reproducible across builds.

---

## 4. Implementation Touchpoints
1. **Parser / Sema (`parse_primary.c`, `sema/vec_ops.c`, `sema/resolve_path.c`)**: Allow `vec(T, N).method(...)` type-expression receiver in call position and type-check the new intrinsic methods.
2. **SIR (`sir/intrin.h`, `sir/build_call.c`)**: Add SIR intrinsics `SIR_VEC_FMA`, `SIR_VEC_MIN`, `SIR_VEC_MAX`, `SIR_VEC_REDUCE_ADD`, `SIR_VEC_REDUCE_MIN`, `SIR_VEC_REDUCE_MAX`, `SIR_VEC_TO_ARRAY`, `SIR_VEC_FROM_ARRAY`, `SIR_VEC_SELECT`.
3. **Lower (`lower/intrin_vec.c`)**: Emit C99 implementations matching Craft's existing `vec(T, N)` struct/vector representation.
