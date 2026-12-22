# Craft Core File Format (v1)

Status: normative (M7)
References: `spec/rules.md` §C.2, §C.3, §C.3a, §C.4, §D.3; `spec/language.md` §4.1, §7.1, Q151, Q200; `spec/modules-and-tooling.md` §5.

This document specifies the text S-expression `.core` format emitted by `craft --emit-core` and independently verified by the standalone `judge` executable (`compiler/judge/`). It is the sole contract between the compiler (`compiler/src/proof/`) and `judge`.

## 1. Lexical Structure

- Encoding: UTF-8 text.
- Whitespace: ASCII space (`0x20`), tab (`0x09`), LF (`0x0A`), CR (`0x0D`).
- Line comments: `;` to end of line.
- Delimiters: `(` and `)`.
- Atoms: unquoted sequences of non-whitespace, non-delimiter, non-quote characters.
- String literals: `"..."` with escapes `\"`, `\\`, `\n`, `\r`, `\t`, `\xHH`.
- Integers: unsigned decimal (`0`, `42`) or hexadecimal (`0x...`) for 64-bit bit patterns.

## 2. Top-Level Structure

```ebnf
file    = "(" "core" "1" { section } ")" ;
section = target | tests | prelude | layout | tydecl | fndecl | axiom | lawdecl | dcert ;
```

Version `1` is fixed for M7. Unknown section tags are rejected by `judge`.

## 3. Target, Tests, Prelude, and Layout Sections

```ebnf
target  = "(" "target"
            "(" "usize" N ")" "(" "isize" N ")"
            "(" "cshort" N ")" "(" "cint" N ")" "(" "clong" N ")" "(" "clonglong" N ")"
            "(" "ptr" N ")" "(" "endian" ( "little" | "big" ) ")" ")" ;

eval    = "(" "eval" "(" "fuel" N ")" "(" "max-depth" N ")" ")" ;

tests   = "(" "tests" "(" "seed" HEX64 ")" "(" "maxlen" N ")" ")" ;

prelude = "(" "prelude" "(" "sha256" HEX64 ")" "(" "entries" N ")" ")" ;

layout  = "(" "layout" { "(" "type" TYPE "(" "size" N ")" "(" "align" N ")" ")" } ")" ;
```

`prelude` records the SHA-256 digest of `compiler/prelude/laws.craft` and its entry count. `judge` checks the digest when `--prelude PATH` is supplied.

## 4. Type Syntax and Nominal Type Declarations

```ebnf
TYPE = "bool" | "char" | "unit" | "str" | "prop"
     | "i8" | "i16" | "i32" | "i64" | "u8" | "u16" | "u32" | "u64"
     | "(" "array" TYPE N ")"
     | "(" "slice" TYPE ")"
     | "(" "tuple" { TYPE } ")"
     | "(" "struct" NAME { TYPE } ")"
     | "(" "enum" NAME { TYPE } ")"
     | "(" "param" NAME N ")"
     | "(" "fn" "(" { TYPE } ")" TYPE ")" ;

tydecl = "(" "struct-decl" NAME { "(" "field" NAME TYPE ")" } ")"
       | "(" "enum-decl" NAME "(" "underlying" ( TYPE | "none" ) ")"
           { "(" "variant" NAME "(" "disc" N ")" { TYPE } ")" } ")" ;
```

Every `enum-decl` carries its underlying integer type (or `none`) and the exact discriminant value `disc` of every variant (Q200), so `judge` re-derives `as` and `from_int` casts without consulting compiler internals.

## 5. First-Order Terms and Statements

```ebnf
TERM = "(" "lit" TYPE N ")"
     | "(" "lit-bool" ( "true" | "false" ) ")"
     | "(" "lit-char" N ")"
     | "(" "lit-str" STRING ")"
     | "(" "var" NAME ")"
     | "(" "bvar" N ")"
     | "(" "prim" OP TYPE { TERM } ")"
     | "(" "cast" TYPE TERM ")"
     | "(" "call" NAME "(" { TYPE } ")" { TERM } ")"
     | "(" "if" TERM TERM TERM ")"
     | "(" "match" TERM { "(" "arm" PAT TERM ")" } ")"
     | "(" "let" NAME TERM TERM ")"
     | "(" "tuple" { TERM } ")"
     | "(" "struct" NAME { TERM } ")"
     | "(" "array" { TERM } ")"
     | "(" "variant" NAME N { TERM } ")"
     | "(" "field" NAME N TERM ")"
     | "(" "index" TERM TERM ")"
     | "(" "slice" TERM TERM TERM ")"
     | "(" "len" TERM ")"
     | "(" "sizeof" TYPE ")"
     | "(" "alignof" TYPE ")"
     | "(" "lam" NAME TYPE TERM ")"
     | "(" "app" TERM TERM ")" ;

OP   = "add" | "sub" | "mul" | "div" | "rem" | "neg"
     | "shl" | "shr" | "band" | "bor" | "bxor" | "bnot"
     | "not" | "land" | "lor"
     | "eq" | "ne" | "lt" | "le" | "gt" | "ge" ;

PAT  = "_"
     | "(" "pvar" NAME ")"
     | "(" "plit" TERM ")"
     | "(" "pvariant" NAME N { PAT } ")"
     | "(" "ptuple" { PAT } ")" ;

STMT = "(" "block" { STMT } ")"
     | "(" "vardecl" NAME TYPE [ TERM ] ")"
     | "(" "assign" TERM TERM ")"
     | "(" "while" TERM ( TERM | "none" ) STMT ")"
     | "(" "for-range" NAME TERM TERM STMT ")"
     | "(" "if-stmt" TERM STMT [ STMT ] ")"
     | "(" "break" ")"
     | "(" "continue" ")"
     | "(" "return" [ TERM ] ")"
     | TERM ;
```

## 6. Propositions

```ebnf
PROP = "(" "eq" TYPE TERM TERM ")"
     | "(" "holds" TERM ")"
     | "(" "impl" PROP PROP ")"
     | "(" "pi" NAME TYPE PROP ")"       ; forall(x: T, P) encoded as Π
     | "(" "exists" NAME TYPE PROP ")" ;
```

Bound variables inside `pi` (`forall`), `exists`, and `lam` use de Bruijn indices (`(bvar 0)` = innermost binder).

## 7. Proof Terms

```ebnf
PROOF = "(" "refl" PROP ")"
      | "(" "rewrite" TERM PROOF PROOF ")"     ; motive, eq-proof, target-proof
      | "(" "absurd" PROOF ")"
      | "(" "plam" NAME PROP PROOF ")"         ; hypothesis introduction
      | "(" "papp" PROOF ( PROOF | TERM ) ")"  ; unary application
      | "(" "lemma" NAME { TERM | PROOF } ")"
      | "(" "ih" NAME { TERM | PROOF } ")"
      | "(" "consth" NAME PROP PROOF PROOF ")"
      | "(" "match" TERM { "(" "arm" PAT PROOF ")" } ")"
      | "(" "if" TERM PROOF PROOF ")"
      | "(" "todo" ")" ;
```

## 8. Function, Axiom, and Law Declarations

```ebnf
fndecl  = "(" "fn" NAME
            "(" "tparams" { NAME } ")"
            "(" "params" { "(" NAME TYPE MODE ")" } ")"
            "(" "ret" TYPE ")"
            "(" "body" STMT ")"
            [ "(" "hint" "(" "measure" N ")" ")" ] ")" ;

MODE    = "val" | "ref" | "mut" ;

axiom   = "(" "axiom" NAME
            "(" "mode" ( "assume" | "test" ) ")"
            ( "(" "reason" STRING ")" | "(" "domain" STRING ")" )
            "(" "params" { "(" NAME TYPE ")" } ")"
            "(" "prop" PROP ")" ")" ;

lawdecl = "(" "law" NAME
            "(" "mode" ( "proof" | "test" | "assume" | "check" ) ")"
            "(" "tparams" { NAME } ")"
            "(" "params" { "(" NAME TYPE ")" } ")"
            "(" "prop" PROP ")"
            [ "(" "proof" PROOF ")" ]
            "(" "claims" { NAME } ")" ")" ;
```

## 9. C.3a Discharge Certificates (`dcert`)

```ebnf
dcert = "(" "dcert" N
          "(" "call" N ")"
          "(" "point" N ")"
          "(" "req" TERM ")"
          "(" "deriv" DERIV ")"
          "(" "facts" { FACT } ")" ")" ;

FACT  = "(" "fact" TERM ( "true" | "false" ) ORIGIN N "(" "roots" { N } ")" ")" ;
ORIGIN = "if" | "while" | "match" | "short-circuit" ;

DERIV = "(" "d-fact" N ")"
      | "(" "d-not" DERIV ")"
      | "(" "d-and" DERIV DERIV ")"
      | "(" "d-or" DERIV DERIV ")"
      | "(" "d-eqbool" DERIV DERIV ")"
      | "(" "d-closed" TERM ( "true" | "false" ) ")" ;
```

No CFG or borrow-event stream is recorded in `.core` (path-walk verification stays in the main checker; `judge` prints `requires discharges: main checker only`).

## 10. Example (`count_down_zero`)

```lisp
(core 1
  (target (usize 64) (isize 64) (cshort 16) (cint 32) (clong 64) (clonglong 64) (ptr 64))
  (tests (seed 0x5afec0de5afec0de) (maxlen 16))
  (prelude (sha256 0000000000000000000000000000000000000000000000000000000000000000) (entries 0))
  (fn count_down (tparams) (params (n u32 val)) (ret u32)
    (body (if (prim eq bool (var n) (lit u32 0))
              (return (lit u32 0))
              (return (call count_down () (prim sub u32 (var n) (lit u32 1))))))
    (hint (measure 0)))
  (law count_down_zero (mode proof) (tparams) (params (n u32))
    (prop (eq u32 (call count_down () (var n)) (lit u32 0)))
    (proof (match (var n)
      (arm (plit (lit u32 0))
           (refl (eq u32 (call count_down () (lit u32 0)) (lit u32 0))))
      (arm _
           (ih count_down_zero (prim sub u32 (var n) (lit u32 1))))))
    (claims)))
```
