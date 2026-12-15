# Proposal: Fix Compilation Pipeline Order and `foreach` Macro Example

Status: **Decided (8a: Choice A, 8b: Approved)**
Addresses: `spec/language.md` §2.2, §3.1, §3.4, §3.5.

## Problem

1. **Impossible linear pipeline (§2.2):**
   §2.2 specifies:
   - Step 2: Lex into tokens
   - Step 3: Evaluate compile-time calls in source order
   - Step 4: Parse into a syntax tree
   - Step 5: Check types
   Because compile-time calls have no `@` at the call site (§3.1), live in lexical scopes, take typed syntax nodes (`expr`, `stmt`, `decl`, `type`), and `when` can change how subsequent code is parsed (§3.4), Step 3 cannot execute before parsing and name resolution.

2. **Bugs in the §3.5 `foreach` example:**
   ```
   comptime fn foreach(list: token, block: token) -> token {
       return quote {
           for i in 0..$list.len {
               $block(list[i]);
           }
       };
   }
   ```
   - `list[i]` omits `$`, so under §3.5's hygiene rule it resolves `list` at the macro definition site (the `token` parameter) rather than the caller's spliced expression.
   - Splicing `$list` twice evaluates the list expression on every iteration (buggy if `$list` is a call with side effects).

## Design Choices

### For the Compilation Pipeline (§2.2)
- **Choice A: Interleaved parse, name-resolution, and compile-time expansion (Recommended)**
  Replace linear steps 3-4 with an interleaved phase: parse top-level items and blocks into an AST; when a `when(...)` or a call resolving to a `comptime fn` in scope is encountered, evaluate it under the interpreter and splice the returned AST node back into the enclosing tree before continuing type/borrow checking.
  - **Pros:** Logically sound; matches how hygienic AST macros work in Rust, Racket, and Zig.
  - **Cons:** `when` can only gate whole items, statements, or expressions (it cannot split arbitrary token sequences mid-construct).
- **Choice B: Syntactically mark macro calls (e.g. `name!(args)` or `@name(args)`)**
  - **Pros:** Parser can identify macro invocations without name resolution.
  - **Cons:** Reverses Q20 (no `@` at call sites).

## Proposed Resolution

1. Update §2.2 to replace steps 3-4 with an **interleaved Parse & Compile-Time Expansion** phase (Choice A), and clarify in §3.4 that `when` operates at item/statement/expression boundaries.
2. Fix the §3.5 `foreach` example to bind `$list` once to a fresh local and use `$` consistently:
   ```
   comptime fn foreach(list: expr, block: expr) -> stmt {
       return quote {
           {
               const _xs = $list;
               for i in 0.._xs.len {
                   $block(_xs[i]);
               }
           }
       };
   }
   ```