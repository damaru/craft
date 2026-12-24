# Proposal: Full Conditional Compilation in `when` Branches

Status: **Implemented** (item-level `when` branches accept `include`/`cinclude` and `use` imports; selected-branch resolution, build planning, `std/math` conditional import, and tests are in place).
Amends/relates: `spec/language.md` §3.4 (conditional compilation), §2.1 (imports/units), §3.3 (import paths), `spec/grammar.md` §2.1 (items/imports) and §2.9 (`when`), `spec/modules-and-tooling.md` §1 and §5 (imports, interfaces, build planning, staleness), `spec/bindings.md` §5 (conditional math binding as a motivating use).
Motivation: Craft already has `when` as its compile-time conditional, but conditional **imports** are not accepted inside `when` item branches. As a result, platform-specific declarations can be selected with `when`, while platform-specific `include` / `cinclude` dependencies cannot. A C `#ifdef LINUX ... #include ... #else ... #endif` has no direct Craft equivalent. This proposal extends item-level `when` branches to allow **all items, including imports**, so Craft supports full conditional compilation rather than only conditional declarations.

---

## 1. What conditional compilation should express

The common cases are conditional declarations and conditional imports:

```craft
when (target.OS == target.Os.Linux) {
    const user: str = "root";
} else when (target.OS == target.Os.Windows) {
    const user: str = "Administrator";
}
```

and:

```craft
when (target.OS == target.Os.Linux) {
    use stdio = cinclude(./stdio.h);
    use fcntl = cinclude(./fcntl.h);
    use io = include(./linux_io.craft);
    const user: str = "root";
} else when (target.OS == target.Os.Windows) {
    use conio = cinclude(./conio.h);
    use io = include(./windows_io.craft);
    const user: str = "Administrator";
}
```

The first example works with the current `when` semantics (only the selected branch enters the syntax tree; duplicate branch-local names are allowed). The second fails today because item-level `when` branches do not admit `include` / `cinclude` / `use` imports. The proposal fixes that gap and defines the dependency, name-resolution, and staleness rules for conditional imports.

---

## 2. Design

### 2.1 Item-level `when` is conditional compilation

An item-level `when` block is itself an item list. Every item kind allowed at file scope is allowed in a `when` branch, including:

- `include(...)`, `use alias = include(...)`
- `cinclude(...)`, `use alias = cinclude(...)`
- `const`, `var`, `struct`, `enum`, `union`, `type`
- `fn`, methods, `extern "C"` blocks, `pub extern "C"` functions
- `protocol`, `implement`, `theorem`, tests
- nested `when` blocks and item-level `comptime fn` calls that expand to items

Only the selected branch is parsed and checked. The untaken branch remains a balanced token tree only; it contributes no items, imports, dependencies, C headers, names, diagnostics, or code.

Branch contents splice into the enclosing unit with no new lexical scope, exactly as today. Name collisions are therefore governed by the selected branch:

- The same name may be declared in two mutually exclusive branches; only the selected one exists.
- A name declared in only one branch exists only when that branch is selected; its use on another target is the normal unresolved-name diagnostic.
- Two names that coexist in the selected branch follow the ordinary duplicate-declaration rules (E201 and friends).

This deliberately supports both of these forms without any `module` type or expression-level imports:

```craft
when (LINUX) {
    const user: str = "root";
} else {
    const user: str = "Administrator";
}
```

```craft
when (LINUX) {
    use io = include(./linux_io.craft);
} else {
    use io = include(./windows_io.craft);
}
```

### 2.2 Conditional imports

Imports are items for conditional-compilation purposes:

```craft
when (target.MATH_BINDING_SYSTEM) {
    use libm = include(./math_libm.craft);
} else {
    use libm = include(./math_core.craft);
}
```

Rules:

- `include(path)` / `cinclude(path)` / `use alias = ...` inside an item-level `when` branch are ordinary import declarations, subject to the same search order, visibility, extension, and path-expression rules as top-level imports.
- The import is resolved only after the branch is selected. Missing files, cycles, or invalid headers in an untaken branch are not errors.
- A selected unqualified `include(...)` brings the module's `pub` names into the enclosing unit, exactly as at top level. A selected `use alias = ...` brings the qualified alias into the enclosing unit and it is visible after the `when` wherever it would be visible if written at top level.
- A branch may contain multiple imports. Different branches may import different modules under the same alias or different aliases.
- Imports remain item-level only: `include` / `cinclude` are not runtime expressions and are not added to expressions by this proposal.
- A later `when` condition may use names made visible by earlier selected branches, subject to the existing source-order rules for compile-time evaluation; a condition may not depend on a name declared only inside itself or in a later item.

### 2.3 Conditions and evaluation order

The existing `when` condition rules are unchanged:

- The condition is a compile-time `const` expression of type `bool`; it is evaluated under the fuel budget.
- A condition with no compile-time value, or a non-`bool` condition, is the existing error at the condition (E511 for an unavailable compile-time value; the existing condition type check otherwise).
- Evaluation happens before parsing and resolving the selected branch. This is the key property that allows a branch to contain imports and declarations valid only on that target.
- Nested and chained `else when` forms behave as today: the first true branch is selected; no later branch is parsed.
- The selected branch's items are expanded in source order, so an import or declaration in a selected branch is visible to items after the `when`.
- A branch that is not selected is lexed only as a balanced token tree; an unbalanced untaken branch is still the existing token-tree error (E104), but its names are not resolved.

### 2.4 Branch-local API differences

Conditional imports select **dependencies**, not a common API. If Linux exposes `stdio.printf` and Windows exposes `conio.printf`, the branch still needs to keep platform-specific calls in branch-local code or behind a common adapter:

```craft
when (target.OS == target.Os.Linux) {
    use stdio = cinclude(./stdio.h);
    fn platform_print(s: str) -> void { unsafe { const _ = stdio.printf(...); } }
} else when (target.OS == target.Os.Windows) {
    use conio = cinclude(./conio.h);
    fn platform_print(s: str) -> void { unsafe { const _ = conio.printf(...); } }
}

fn log_line(s: str) -> void { platform_print(s); }
```

or, for a large shared API:

```craft
// linux_io.craft
pub fn print(s: str) -> void { ... }

// windows_io.craft
pub fn print(s: str) -> void { ... }
```

```craft
when (target.OS == target.Os.Linux) {
    use platform_io = include(./linux_io.craft);
} else when (target.OS == target.Os.Windows) {
    use platform_io = include(./windows_io.craft);
}

fn log_line(s: str) -> void { platform_io.print(s); }
```

Both forms share the same `platform_io` name in mutually exclusive branches. The interface signatures of a branch-local wrapper must be compatible with the code after the `when`; the selected branch is checked on its target. The compiler does not structurally compare different branches across targets in v1; a multi-target CI build verifies each branch.

### 2.5 Interaction with `std/math`

This removes the need for the duplicated implementation branches in `std/math.craft`:

```craft
when (target.MATH_BINDING_SYSTEM) {
    use libm = include(./math_libm.craft);
} else {
    use libm = include(./math_core.craft);
}

pub fn sqrt(x: f64) -> f64 { return libm.call_sqrt(x); }
```

Only the selected implementation module is imported and compiled; the untaken module may be missing on a target where it is not applicable.

---

## 3. Grammar

The grammar already lists `import` as an item body. The change is to make the `when` item-branch item list use the same item production and parser entry as a file list:

```ebnf
item_body = import | const_item | ... | when_form | ... ;
when_form = "when" "(" const_expr ")" item_block
            [ "else" ( when_form | item_block ) ] ;

item_block = "{" { item } "}" ;   (* the branch of an item-level when; includes import *)
```

At statement and expression level the branches remain statement lists and expression blocks, and imports are not allowed there (imports are not statements or expressions). The parser distinguishes item-level `when` from statement/expression `when` at the same positions as today. No new keyword, no expression `include`, and no builtin `module` type is required.

---

## 4. Compiler Implementation Plan

1. **Parser (`parse_item.c`, `parse_import.c`, `parse_ct.c`)**
   - Parse `when` item branches with the same item parser as file scope, including `p_import_ahead` / `p_import`.
   - Preserve the existing rule that untaken branches are stored as balanced token trees and not parsed beyond balance.

2. **Expansion and name resolution (`sema/resolve_unit.c`, `sema/modules.c`, `sema/resolve_import.c`)**
   - During item expansion, select the branch before resolving its contents.
   - Resolve imports encountered in the selected branch exactly like top-level imports: load/ensure the unit or C header, register unqualified names or the qualifier alias, record the dependency.
   - Allow duplicate declarations and aliases in mutually exclusive branches; ordinary duplicate checks apply only among items of the selected branch.
   - Keep visibility and prelude-name rules unchanged.

3. **Dependency graph and build planning (`driver/build_plan.c`, `sema/build_order.c`)**
   - Dependency scanning must evaluate item-level `when` conditions (using the target configuration and previously available constants) before following imports. It must not treat both branches as unconditional dependencies.
   - Condition evaluation must happen before import resolution; selected imports are added to the plan and interface, untaken imports are skipped.
   - Record selected imports (paths, aliases, header/unit identities) in the unit interface; the existing configuration hash already includes target/binding values, so a target or binding change makes the unit stale and forces rebuild.
   - Computed `include(CONST)` paths are evaluated in the same pass (fixing the current build-plan gap where a const name is treated as a literal module path).
   - The selected module is included in capability summaries and the link set; untaken modules are not.

4. **C headers and generated C**
   - For a selected branch's `cinclude` / `use ... = cinclude(...)`, apply the existing header translation, prototype check, and `#include` emission. For an untaken branch, emit nothing and require no header.
   - A `use alias = cinclude(...)` alias is available after the `when` in the selected unit, just like a top-level `cinclude` alias.

5. **Interfaces and staleness**
   - An interface records only the selected branch's imports and their hashes. Changing the condition value or target configuration makes the unit stale and re-evaluates the branch; edits to source conservatively make the unit stale as well.
   - A currently selected branch importing a different module changes the interface's import set and propagates staleness to importers.
   - `--no-rebuild` and prebuilt-interface rules are unchanged: a stale selected dependency reports E404/E406 as today.

---

## 5. Diagnostics and Error Codes

No new diagnostic code is needed; the feature reuses existing codes:

- Missing selected import: E200 (module/header not found).
- Import cycle in selected branches: E202.
- Private item or duplicate declaration in the selected branch: existing E200/E201/E204-family diagnostics.
- Untaken branch unbalanced token tree: E104.
- Non-constant or non-`bool` condition: existing `when` condition diagnostic (E511 where applicable).
- Stale prebuilt interface after changing the condition/target: E404/E406 as today.

---

## 6. Tests

- Conditional `const` values across Linux/Windows targets (`const user = "root"` / `"Administrator"`), with only the selected one visible.
- Conditional `include` and `use` imports selecting two different modules with the same alias and different APIs; only the selected module is compiled/linked.
- Conditional `cinclude` / `use c = cinclude` selecting different headers; only the selected header is emitted in generated C; missing files in the untaken branch are not errors.
- Nested `else when`, nested item-level `when`, and selected imports used by later declarations and bodies.
- Duplicate branch-local names in mutually exclusive branches accepted; duplicate names within one selected branch rejected normally.
- Branch-local wrapper functions and adapter-module pattern for different platform APIs (`stdio.printf` vs `conio.printf`).
- Build with shared `--sci-dir`: switching target/binding re-evaluates `when`, updates imports, and rebuilds; untaken branch edits do not stale the interface.
- `std/math.craft` simplified to conditional `use libm = include(...)`, passing existing stdlib and benchmark parity tests.
- Update `spec/language.md` §3.4, grammar examples, and `book/ch09-metaprogramming.md` to show conditional imports.

---

## 7. Non-goals

- No runtime module values, dynamic import, or reflection over module contents.
- No expression-level `include` / `cinclude`; imports remain compile-time item declarations.
- No structural comparison of different branches' module APIs across targets in v1; building each target verifies its selected branch.
- No change to the existing `when` condition syntax, fuel budget, or untaken-branch lexing rule.
