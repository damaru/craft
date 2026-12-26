# Proposal: Runtime String Interpolation (`f"..."`)

Status: **Implemented** — Phase 1–2: lexer/parser desugaring, `f"..."`/`rf"..."`, implicit `std/str` + `std/fmt` imports, format specifiers, borrowing/evaluation order, and quote `$` splices. Phase 3 includes comptime folding via `meta.concat`/`meta.format_fstring` and zero-allocation streaming for the `io.print`/`println`/`eprint`/`eprintln` sink family; streaming `fmt.write` sinks remain future work.
Amends/relates: `spec/grammar.md` §1.6 (string literals), §2.8 (expressions), `spec/language.md` §1.5, §7, `compiler/std/fmt.craft`, `compiler/std/str.craft`, `compiler/src/syntax/lex_str.c`, `compiler/src/sema/sugar_*.c`.
Motivation: Craft already has compile-time string concatenation (`meta.concat` / `meta.to_text`) and `io.println(a, b, ...)`, but building formatted runtime strings (CLI output, HTTP/JSON messages, benchmark tables, error messages) currently requires verbose imperative `String.push_str` / `append_u64` sequences. Runtime string interpolation (`f"..."`) provides concise, type-checked, zero-format-parsing-overhead string formatting that lowers directly to `std/fmt` and `std/str`.

---

## 1. Syntax (`f"..."`)

### 1.1 Why `f"..."` instead of `"$x"`?
- Plain `"..."` strings remain 100% literal (no accidental interpolation in regexes, shell snippets, SQL, or HTML/JS).
- `$` is already Craft's splice sigil inside `quote { ... }`. Using `f"..."` with `{expr}` avoids any syntactic or visual collision between macro splicing (`$x`) and runtime string interpolation (`{x}`).

### 1.2 Grammar & Lexical Rules
```ebnf
fstring_literal = "f" '"' { fstring_part } '"' ;
fstring_part    = fstring_text
                | "{{" | "}}"                         (* literal '{' and '}' *)
                | "{" expr [ ":" fmt_spec ] "}" ;     (* interpolated expression *)
```

- Raw interpolated strings: `rf"..."` (backslashes are literal, `{expr}` still interpolates, `{{`/`}}` escape braces).
- Standard escape sequences (`\n`, `\t`, `\"`, `\\`, `\u{...}`) work inside `f"..."` text segments exactly as in `"..."`.
- Arbitrary Craft expressions are permitted inside `{ ... }` (including function calls, field access, indexing, and nested string literals: `f"user={user.name}, ok={if n > 0 { "yes" } else { "no" }}"`).

### 1.3 Format Specifiers (`:fmt_spec`)
Parsed at **compile time** (invalid specifiers are compile errors, never runtime panics):

| Specifier | Meaning | Protocol Required |
|---|---|---|
| *(none)* | Default display formatting | `fmt.Display(T)` |
| `:?` | Debug representation | `fmt.Debug(T)` |
| `:x` / `:X` | Lowercase / uppercase hexadecimal | `fmt.LowerHex(T)` / `fmt.UpperHex(T)` |
| `:b` | Binary | `fmt.Binary(T)` |
| `:.N` | Fixed decimal precision (`f32`/`f64`, e.g. `:.4`) | `fmt.Display(T)` (float) |
| `:[fill][<\|^\|>][width]` | Alignment & minimum width (e.g. `:>8`, `:04`) | `fmt.Display(T)` |

---

## 2. Semantics & Desugaring

### 2.1 Zero Runtime Format-String Parsing
`f"step {step:>4} / {total} | loss {loss:.4}"` is parsed by the compiler into alternating literal chunks and typed formatting calls, desugaring to:

```craft
{
    var _buf: str.String = str.String.with_capacity(32);
    _buf.push_str("step ");
    fmt.display_with(^_buf, &step, fmt.Spec { align: fmt.Align.Right, width: 4, ... });
    _buf.push_str(" / ");
    fmt.display(^_buf, &total);
    _buf.push_str(" | loss ");
    fmt.display_with(^_buf, &loss, fmt.Spec { precision: Some(4), ... });
    _buf
}
```

### 2.2 Type & Allocation Behavior
- The type of an `f"..."` expression is **`std/str.String`** (owned, heap-allocated UTF-8 string).
- **Pre-sized capacity**: the compiler estimates initial capacity from the sum of literal chunk lengths plus a small constant per placeholder to avoid repeated reallocations.
- **Borrowing & Evaluation Order**:
  - Interpolated expressions are evaluated strictly **left-to-right** in the caller's scope.
  - Values are borrowed (`&expr`) for `fmt.Display` / `fmt.Debug`, so `f"x={s}"` does **not** move `s`!
- **Freestanding / No-Alloc Compatibility**:
  - Because `f"..."` allocates a `std/str.String`, using it in a freestanding (`no_std` / no-allocator) unit is a compile error unless written into an explicit writer via `fmt.write(^writer, f"...")`.
  - **Zero-allocation sink optimization**: `io.println(f"...")`, `io.eprintln(f"...")`, and `fmt.write(^w, f"...")` can desugar directly to streaming writes into the target `Writer` without allocating an intermediate `String`.

### 2.3 Interaction with `comptime` and `quote`
- Inside `comptime fn`: `f"..."` with compile-time-evaluable expressions can fold to `str(static)` (using `meta.concat` / `meta.to_text`), unifying compile-time and runtime string formatting under one syntax!
- Inside `quote { ... }`: `$x` continues to splice macro tokens while `f"val={y}"` interpolates runtime variable `y` in the generated code (and `f"val={$y}"` splices a caller expression into an `f"..."` literal cleanly!).

---

## 3. Examples

```craft
// Before:
var line: text.String = text.String.from_str(req.method.as_str());
line.push_str(" ");
line.push_str(req.path.as_str());
line.push_str(" ");
u.append_u64(^line, r.status as u64);
line.push_str(" peer=");
line.push_str(peer);
io.eprintln(line.as_str());

// After:
io.eprintln(f"{req.method.as_str()} {req.path.as_str()} {r.status} peer={peer}");
```

```craft
// Benchmark formatting (comparing with microgpt.blood):
io.println(f"step {done:>4} / {num_steps} | loss {loss:.4} (avg {avg:.4})");
```

---

## 4. Phased Implementation Plan

1. **Phase 1 — Lexer & AST**: Lex `f"..."` (and `rf"..."`) into `NK_FSTRING` containing alternating `NK_STRING` chunks and `(expr, FmtSpec)` pairs; parse `{expr}` using the existing expression parser with balanced brace tracking.
2. **Phase 2 — Sema Desugaring**: Desugar `NK_FSTRING` in `sema/sugar_fstr.c` into `std/str.String` + `std/fmt` `Display`/`Debug` calls, checking protocol satisfaction and format-specifier validity at compile time.
3. **Phase 3 — Optimizations & `comptime`**: Add zero-alloc sink lowering for `fmt.write(^w, f"...")` / `io.println(f"...")` and `comptime` folding to `str(static)`.
