# Proposal: Extended Inline Assembly (`asm`)

Status: **Draft proposal** (not adopted).
Amends/relates: `spec/grammar.md` §2.6 (`asm_stmt`), `spec/language.md` §1.4, §12 (`unsafe`), `compiler/src/syntax/parse_stmt.c`, `compiler/src/sir/`, `compiler/src/lower/intrin_asm.c`, `docs/plans/multi-backend-codegen.md`.
Motivation: Craft currently parses `asm("template", op1, op2);` inside `unsafe`, but `compiler/src/lower/intrin_asm.c` only emits `__asm__ volatile(args[0]);` — ignoring all operands, providing no outputs/inputs/clobbers/options, and failing under `--strict-c` (`-std=c99 -pedantic`). Systems code (kernels, SIMD kernels, syscalls, spinlocks, bare-metal MMIO) needs safe-to-check, structured extended inline assembly that lowers cleanly to both C99 (GCC/Clang) and future LLVM/native backends.

---

## 1. Problem

1. **Operands are dropped:** `asm("mov %0, %1", a, b);` parses today, but `intrin_asm_emit` only emits `args[0]` (`__asm__ volatile("mov %0, %1");`), silently dropping `a` and `b`.
2. **No direction or clobber metadata:** Without explicit `in`, `out`, `inout`, and `clobber` clauses, the borrow checker cannot tell which places are read vs. written, and the C/LLVM backend cannot inform the register allocator which registers or memory are modified.
3. **`--strict-c` incompatibility:** Emitting bare `__asm__` under `-std=c99 -pedantic -Werror` fails on GCC/Clang unless prefixed with `__extension__`.
4. **Target portability:** Inline assembly is architecture-specific, so register classes and target availability (`x86_64`, `aarch64`, `arm32`, `wasm32`) must be validated against `TargetCfg`.

---

## 2. Syntax (`spec/grammar.md` §2.6)

Backwards-compatible extension of `asm_stmt`:

```ebnf
asm_stmt    = "asm" "(" string_literal { "," asm_item } [ "," ] ")" ";" ;
asm_item    = asm_dir "(" asm_reg ")" expr
            | "const" const_expr
            | "clobber" "(" string_literal { "," string_literal } [ "," ] ")"
            | "options" "(" asm_opt { "," asm_opt } [ "," ] ")" ;

asm_dir     = "in" | "out" | "inout" | "lateout" ;          (* contextual inside asm(...) *)
asm_reg     = ident | string_literal ;                      (* class: reg/freg/vreg, or physical: "rax" *)
asm_opt     = "pure" | "nomem" | "nostack" | "preserves_flags" | "readonly" | "noreturn" | "att_syntax" ;
```

### Examples

```craft
// 1. Template-only (unchanged, backwards-compatible)
unsafe {
    asm("nop");
}

// 2. Inputs, outputs, and options
fn rdtsc() -> u64 {
    var lo: u32 = 0;
    var hi: u32 = 0;
    unsafe {
        asm(
            "rdtsc",
            out("eax") lo,
            out("edx") hi,
            options(nomem, nostack, preserves_flags),
        );
    }
    return ((hi as u64) << 32) | (lo as u64);
}

// 3. Generic register class + inout + memory clobber
fn add_asm(var a: u64, b: u64) -> u64 {
    unsafe {
        asm(
            "add {0}, {1}",
            inout(reg) a,
            in(reg) b,
            clobber("cc"),
            options(pure, nomem, nostack),
        );
    }
    return a;
}
```

---

## 3. Semantics, Safety & Borrow-Checker Integration

1. **`unsafe`-only:** `asm(...)` outside `unsafe` is `E400`. Forbidden in `comptime fn`, `requires`/`ensures`, and `theorem` (`E513` / `E601`).
2. **Template validation:**
   - The template must be a compile-time `str(static)` literal.
   - Positional placeholders `{0}`, `{1}`, ... are bounds-checked against the number of `in`/`out`/`inout`/`lateout`/`const` operands at compile time (`{{` and `}}` escape literal braces).
3. **Register classes (target-checked via `TargetCfg`):**
   - Portable classes: `reg` (general-purpose integer/pointer), `freg` (scalar float), `vreg` (SIMD vector).
   - Physical registers: string literals validated per target arch (e.g. `"rax"`, `"rdx"`, `"xmm0"` on `x86_64`; `"x0"`..`"x30"` on `aarch64`).
   - Targets without inline assembly (e.g. `wasm32-*` or unknown generic target) fail at compile time with a clear target diagnostic.
4. **SIR & Borrow Checker (`compiler/src/sir/`, `compiler/src/check/`):**
   - `in(reg) e` lowers as a normal `SirOperand` read (borrows/moves `e` like a function argument).
   - `out(reg) p` / `lateout(reg) p` require `p` to be a mutable `SirPlace` (`var` local or `^` place); borrowck checks exclusive write access and treats `p` as initialized after the `asm` statement.
   - `inout(reg) p` requires an initialized mutable `SirPlace`, reading then writing it.
   - `options(noreturn)` marks the SIR terminator as diverging (`TM_CALL` with `diverges = 1` / `TM_TRAP`-like control flow), allowing the enclosing function to omit a trailing `return`.
5. **Default conservatism:** Without `options(pure)` / `options(nomem)`, `asm(...)` is treated as side-effectful (`volatile`) and potentially reading/writing memory.

---

## 4. Lowering Across Backends

### 4.1 C99 Backend (`compiler/src/lower/intrin_asm.c`)
- Prefixes emission with `__extension__ __asm__` (with `volatile` unless `options(pure)` is set) so `--strict-c` (`-std=c99 -pedantic -Werror`) compiles cleanly on GCC and Clang.
- Translates `{i}` placeholders to GCC/Clang `%i` operand indices (defaulting to Intel/AT&T per target or `att_syntax`).
- Maps operand classes and directions to GCC/Clang constraints:
  - `out(reg)` -> `"=&r"` (earlyclobber by default unless `lateout`, which emits `"=r"`)
  - `inout(reg)` -> `"+r"`
  - `in(reg)` -> `"r"`
  - `const N` -> `"i"`
  - Physical register `out("eax") lo` -> local register variable `register uint32_t _asm_0 __asm__("eax");` bound with `"=r"(_asm_0)`.
- Appends `clobber(...)` strings (`"memory"`, `"cc"`, register names); omits `"memory"` only when `options(nomem)` is set.

### 4.2 Clang/LLVM Backend (`docs/plans/multi-backend-codegen.md`)
- Lowers directly to LLVM inline assembly:
  ```llvm
  %res = call i64 asm sideeffect "add $0, $1", "=r,0,r,~{cc}"(i64 %a, i64 %b)
  ```
- Maps `options(pure)` -> no `sideeffect`, `options(nomem)` -> `memory(none)`, `options(noreturn)` -> `unreachable`.

---

## 5. Staged Implementation Plan

1. **Stage 1 — Parser, AST & C Backend:**
   - Extend `NK_ASM` in `ast.h` and `parse_stmt.c` to parse `in`/`out`/`inout`/`lateout`, `const`, `clobber`, and `options` while keeping `asm("nop");` valid.
   - Lower structured `asm` through SIR to `__extension__ __asm__ volatile(...)` in `compiler/src/lower/intrin_asm.c`.
   - Add `run` conformance tests for `x86_64` / `aarch64` (`asm("nop")`, `inout`/`in`/`out`, `--strict-c` compatibility) and `err_` tests (non-`unsafe`, bad placeholder index, immutable `out` place).
2. **Stage 2 — Borrow Checker & Target Validation:**
   - Enforce exclusive place checks and definite-initialization via `out(...)` in `compiler/src/check/`.
   - Validate register names/classes against `TargetCfg`.
3. **Stage 3 — LLVM / Native Backends:**
   - Wire LLVM IR `call asm` lowering in `src/codegen_llvm/ll_intrin.c`.
