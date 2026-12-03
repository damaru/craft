#!/usr/bin/env python3
"""Throwaway SafeC spike: lowers the cat.sc subset to strictly conforming C99.

Scope (see spike-cat.md): no borrow checking, no lifetime checks, no unsafe
checks, no compile-time evaluation. Only the constructs used by examples/cat.sc.
Usage: safec_spike.py INPUT.sc OUTPUT.c
"""
import re
import sys

KEYWORDS = {"const", "var", "fn", "unsafe", "struct", "if", "else", "while",
            "match", "default", "return", "as", "true", "false", "null"}

TOKEN_RE = re.compile(r"""
    (?P<ws>\s+)
  | (?P<comment>//[^\n]*)
  | (?P<num>0[xX][0-9a-fA-F]+|\d+)
  | (?P<str>"(?:[^"\\]|\\.)*")
  | (?P<op>\.\.=|\.\.|->|=>|==|!=|<=|>=|&&|\|\||<<|>>|[-+*/%<>=!&^|~()\[\]{};:,.$@])
  | (?P<id>[A-Za-z_][A-Za-z0-9_]*)
""", re.VERBOSE)


class Tok:
    def __init__(self, kind, val, line):
        self.kind, self.val, self.line = kind, val, line

    def __repr__(self):
        return f"{self.kind}:{self.val}@{self.line}"


def lex(src):
    out, pos, line = [], 0, 1
    while pos < len(src):
        m = TOKEN_RE.match(src, pos)
        if not m:
            raise SyntaxError(f"line {line}: unexpected character {src[pos]!r}")
        text = m.group(0)
        kind = m.lastgroup
        if kind not in ("ws", "comment"):
            out.append(Tok(kind, text, line))
        line += text.count("\n")
        pos = m.end()
    out.append(Tok("eof", "", line))
    return out


class Parser:
    def __init__(self, toks):
        self.t = toks
        self.i = 0

    def peek(self, k=0):
        return self.t[self.i + k]

    def take(self, val=None):
        tok = self.t[self.i]
        if val is not None and tok.val != val:
            raise SyntaxError(f"line {tok.line}: expected {val!r}, got {tok.val!r}")
        self.i += 1
        return tok

    def accept(self, val):
        if self.peek().val == val:
            self.i += 1
            return True
        return False

    # ---- types -------------------------------------------------------------
    def type_(self):
        tok = self.peek()
        if tok.val in ("own", "ptr", "gc", "ref", "mut", "slice", "slice_mut", "array"):
            ctor = self.take().val
            if self.peek().val != "(":
                # prefix sugar (FR-20.7): single-argument constructor without parentheses
                return ("ctor", ctor, [("type", self.type_())])
            self.take("(")
            args = []
            # ref/mut/slice take an optional lifetime first; ctor args are types or lifetimes
            if ctor in ("ref", "mut", "slice", "slice_mut") and self.peek().kind == "id" \
                    and self.peek(1).val == ",":
                life = self.take().val
                self.take(",")
                args.append(("life", life))
            args.append(("type", self.type_()))
            self.take(")")
            return ("ctor", ctor, args)
        if tok.val == "[":
            self.take("[")
            if self.accept("]"):
                return ("slice_of", self.type_())
            n = self.expr()
            self.take("]")
            return ("array_of", n, self.type_())
        if tok.val == "*":
            raise SyntaxError(f"line {tok.line}: '*' type is not SafeC; use ptr(T)")
        if tok.kind == "id":
            return ("name", self.take().val)
        raise SyntaxError(f"line {tok.line}: bad type near {tok.val!r}")

    # ---- expressions (precedence climbing) --------------------------------
    BIN = {"||": 1, "&&": 2, "==": 3, "!=": 3, "<": 4, "<=": 4, ">": 4, ">=": 4,
           "+": 5, "-": 5, "*": 6, "/": 6, "%": 6}

    def expr(self, min_prec=1):
        lhs = self.unary()
        while True:
            op = self.peek().val
            if op == "as" or (op == ".." or op == "..="):
                break
            prec = self.BIN.get(op)
            if prec is None or prec < min_prec:
                break
            self.take()
            rhs = self.expr(prec + 1)
            lhs = ("bin", op, lhs, rhs)
        return lhs

    def unary(self):
        tok = self.peek()
        if tok.val in ("-", "!", "*", "&", "^"):
            self.take()
            return ("un", tok.val, self.unary())
        e = self.postfix()
        while self.peek().val == "as":
            self.take()
            e = ("cast", e, self.type_())
        return e

    def postfix(self):
        e = self.primary()
        while True:
            v = self.peek().val
            if v == ".":
                self.take()
                e = ("field", e, self.take().val)
            elif v == "[":
                self.take()
                lo = None
                if self.peek().val == "..":
                    self.take()
                    hi = self.expr()
                    self.take("]")
                    e = ("slice_range", e, None, hi)
                    continue
                idx = self.expr()
                if self.peek().val in ("..", "..="):
                    op = self.take().val
                    hi = self.expr()
                    self.take("]")
                    e = ("slice_range", e, idx, hi, op)
                else:
                    self.take("]")
                    e = ("index", e, idx)
            elif v == "(":
                self.take()
                args = []
                if not self.accept(")"):
                    args.append(self.expr())
                    while self.accept(","):
                        args.append(self.expr())
                    self.take(")")
                e = ("call", e, args)
            else:
                return e

    def primary(self):
        tok = self.take()
        if tok.kind == "num":
            return ("num", tok.val)
        if tok.kind == "str":
            return ("str", tok.val)
        if tok.val == "true":
            return ("bool", "1")
        if tok.val == "false":
            return ("bool", "0")
        if tok.val == "null":
            return ("null",)
        if tok.val == "(":
            e = self.expr()
            self.take(")")
            return e
        if tok.kind == "id":
            return ("id", tok.val)
        raise SyntaxError(f"line {tok.line}: unexpected {tok.val!r} in expression")

    # ---- statements --------------------------------------------------------
    def block(self):
        self.take("{")
        stmts = []
        while not self.accept("}"):
            stmts.append(self.stmt())
        return stmts

    def stmt(self):
        tok = self.peek()
        if tok.val in ("const", "var"):
            kind = self.take().val
            name = self.take().kind == "id"
            name = self.toks_prev_val()
            typ = None
            if self.accept(":"):
                typ = self.type_()
            self.take("=")
            init = self.expr()
            self.take(";")
            return ("decl", kind, name, typ, init)
        if tok.val == "return":
            self.take()
            if self.accept(";"):
                return ("return", None)
            e = self.expr()
            self.take(";")
            return ("return", e)
        if tok.val == "while":
            self.take()
            cond = self.expr()
            return ("while", cond, self.block())
        if tok.val == "if":
            self.take()
            cond = self.expr()
            then = self.block()
            els = None
            if self.accept("else"):
                if self.peek().val == "if":
                    els = [self.stmt()]
                else:
                    els = self.block()
            return ("if", cond, then, els)
        if tok.val == "match":
            self.take()
            scrut = self.expr()
            self.take("{")
            arms = []
            while not self.accept("}"):
                if self.accept("default"):
                    pat = ("default",)
                else:
                    neg = self.accept("-")
                    num = self.take()
                    if num.kind != "num":
                        raise SyntaxError(f"line {num.line}: match arm needs an integer literal or default")
                    pat = ("int", ("-" if neg else "") + num.val)
                self.take("=>")
                body = self.block()
                arms.append((pat, body))
                self.accept(",")
            return ("match", scrut, arms)
        if tok.val == "unsafe":
            self.take()
            return ("unsafe", self.block())
        # assignment or expression statement
        lhs = self.expr()
        if self.peek().val in ("=", "+=", "-="):
            op = self.take().val
            rhs = self.expr()
            self.take(";")
            return ("assign", op, lhs, rhs)
        self.take(";")
        return ("expr", lhs)

    def toks_prev_val(self):
        return self.t[self.i - 1].val

    # ---- top level ---------------------------------------------------------
    def program(self):
        items = []
        while self.peek().kind != "eof":
            items.append(self.item())
        return items

    def item(self):
        tok = self.peek()
        if tok.val == "const":
            self.take()
            name = self.take().val
            self.take(":")
            typ = self.type_()
            self.take("=")
            e = self.expr()
            self.take(";")
            return ("const", name, typ, e)
        if tok.val == "struct":
            self.take()
            name = self.take().val
            self.take("{")
            fields = []
            while not self.accept("}"):
                fname = self.take().val
                self.take(":")
                fields.append((fname, self.type_()))
                self.accept(",")
            return ("struct", name, fields)
        is_unsafe = self.accept("unsafe")
        self.take("fn")
        name = self.take().val
        self.take("(")
        params = []
        if not self.accept(")"):
            while True:
                pname = self.take().val
                self.take(":")
                if self.peek().val == "lifetime":
                    self.take()
                    params.append((pname, ("lifetime",)))
                else:
                    params.append((pname, self.type_()))
                if not self.accept(","):
                    break
            self.take(")")
        self.take("->")
        ret = self.type_()
        if self.accept(";"):
            return ("extern", name, params, ret, is_unsafe)
        body = self.block()
        return ("fn", name, params, ret, body, is_unsafe)


# ---- lowering ---------------------------------------------------------------

class Lower:
    def __init__(self):
        self.structs = {}          # name -> fields
        self.consts = {}           # name -> (ctype, c-expression)
        self.slices = set()        # element C types needing a slice struct
        self.fn_ret = {}           # fn name -> SafeC return type (AST)
        self.fn_params = {}        # fn name -> params
        self.struct_names = set()

    def ctype(self, t):
        if t is None:
            return "void"
        kind = t[0]
        if kind == "name":
            n = t[1]
            return {"i8": "int8_t", "i16": "int16_t", "i32": "int32_t", "i64": "int64_t",
                    "u8": "uint8_t", "u16": "uint16_t", "u32": "uint32_t", "u64": "uint64_t",
                    "bool": "bool", "void": "void", "f32": "float", "f64": "double"}.get(n, n)
        if kind == "ctor":
            c, args = t[1], t[2]
            inner = args[-1][1]
            if c in ("own", "ptr", "gc", "ref", "mut"):
                return self.ctype(inner) + " *"
            if c in ("slice", "slice_mut"):
                elem = self.ctype(inner)
                self.slices.add(elem)
                return self.slice_struct_name(elem)
        if kind == "slice_of":
            elem = self.ctype(t[1])
            self.slices.add(elem)
            return self.slice_struct_name(elem)
        if kind == "array_of":
            return self.ctype(t[2])
        raise SyntaxError(f"cannot lower type {t!r}")

    def slice_struct_name(self, elem):
        return "slice_" + elem.replace(" ", "").replace("*", "p")

    def emit_slices(self):
        out = []
        self.slices.add("uint8_t *")
        for elem in sorted(self.slices):
            n = self.slice_struct_name(elem)
            out.append(f"typedef struct {{ {elem} *ptr; uint64_t len; }} {n};")
        return out

    def expr_c(self, e, types):
        k = e[0]
        if k == "num":
            return e[1]
        if k == "bool":
            return e[1]
        if k == "null":
            return "NULL"
        if k == "id":
            return e[1]
        if k == "un":
            op = e[1]
            inner = self.expr_c(e[2], types)
            if op in ("&", "^"):
                if e[2][0] == "id" and self.is_pointer_expr(e[2], types):
                    return inner
                return f"(&{inner})"
            return f"({op}{inner})"
        if k == "bin":
            return f"({self.expr_c(e[2], types)} {e[1]} {self.expr_c(e[3], types)})"
        if k == "cast":
            return f"(({self.ctype(e[2])})({self.expr_c(e[1], types)}))"
        if k == "field":
            base = self.expr_c(e[1], types)
            name = e[2]
            if name == "len" or name == "length":
                # `.len` on a slice is its len member
                return f"({base}).len"
            if self.is_pointer_expr(e[1], types):
                return f"({base})->{name}"
            return f"({base}).{name}"
        if k == "index":
            base = self.expr_c(e[1], types)
            idx = self.expr_c(e[2], types)
            if e[1][0] == "id":
                t = types.get(e[1][1])
                if t is not None and (t[0] == "slice_of" or (t[0] == "ctor" and t[1] in ("slice", "slice_mut"))):
                    return f"{base}.ptr[{idx}]"
            return f"{base}[{idx}]"
        if k == "slice_range":
            base = self.expr_c(e[1], types)
            lo = "0" if e[2] is None else self.expr_c(e[2], types)
            hi = self.expr_c(e[3], types)
            incl = len(e) > 4 and e[4] == "..="
            n = f"(({hi}) + 1 - ({lo}))" if incl else f"(({hi}) - ({lo}))"
            elem = self.elem_of(e[1], types)
            sname = self.slice_struct_name(elem)
            ptr = self.array_decay(e[1], types, base)
            return f"(({sname}){{ {ptr} + ({lo}), (uint64_t)({n}) }})"
        if k == "call":
            fn = e[1][1]
            args = e[2]
            if fn == "raw_ptr":
                a = args[0]
                base = self.expr_c(a, types)
                if a[0] == "field":
                    return f"(({base}))"  # an array field decays to its first element
                if a[0] == "id":
                    t = types.get(a[1])
                    if t is not None and (t[0] == "slice_of" or (t[0] == "ctor" and t[1] in ("slice", "slice_mut"))):
                        return f"{base}.ptr"
                return f"(({base}))"
            if fn == "alloc_own":
                t = args[0][1]
                return f"(({self.ctype(('ctor','own',[('type',('name',t))]))})calloc(1, sizeof({t})))" \
                    if False else f"(({t} *)calloc(1, sizeof({t})))"
            if fn == "free":
                return f"free({self.expr_c(args[0], types)})"
            if fn == "open":
                return f"open((const char *){self.expr_c(args[0], types)}, {self.expr_c(args[1], types)})"
            return f"{fn}({', '.join(self.expr_c(a, types) for a in args)})"
        if k == "str":
            return e[1]
        raise SyntaxError(f"cannot lower expression {e!r}")

    def is_pointer_expr(self, e, types):
        """True when `e` is a name whose declared type is own/ptr/ref/mut (auto-deref, spec 7.2)."""
        if e[0] == "id":
            t = types.get(e[1])
            return t is not None and t[0] == "ctor" and t[1] in ("own", "ptr", "gc", "ref", "mut")
        return False

    def array_decay(self, e, types, base):
        """Pointer to the first element of an array-valued or slice-valued expression."""
        if e[0] == "field":
            # chunk.data where chunk is a pointer or borrow: (chunk)->data decays to its address
            if self.is_pointer_expr(e[1], types):
                return f"({base})"
            return f"({base})"
        if e[0] == "id":
            t = types.get(e[1])
            if t is not None and (t[0] == "slice_of" or (t[0] == "ctor" and t[1] in ("slice", "slice_mut"))):
                return f"{base}.ptr"
        return f"({base})"

    def elem_of(self, e, types):
        # element C type of a slice-valued expression, from declared types
        if e[0] == "id":
            t = types.get(e[1])
            if t and t[0] == "ctor" and t[1] in ("slice", "slice_mut"):
                return self.ctype(t[2][-1][1])
            if t and t[0] == "slice_of":
                return self.ctype(t[1])
            if t and t[0] == "ctor" and t[1] == "ref":
                pass
        if e[0] == "field":
            base = e[1]
            if base[0] == "id" and types.get(base[1]) is not None:
                sname = self.struct_of_type(types[base[1]])
                fields = dict(self.structs.get(sname, []))
                ft = fields.get(e[2])
                if ft and ft[0] == "array_of":
                    return self.ctype(ft[2])
        return "uint8_t"

    def struct_of_type(self, t):
        """Name of the struct a (possibly constructor-wrapped) type refers to."""
        while t is not None and t[0] == "ctor":
            t = t[2][-1][1]
        if t is not None and t[0] == "name":
            return t[1]
        return None

    def stmts(self, body, types, indent):
        lines = []
        pad = "    " * indent
        for s in body:
            lines.extend(self.stmt(s, types, indent))
        return lines

    def stmt(self, s, types, indent):
        pad = "    " * indent
        k = s[0]
        if k == "decl":
            _, kind, name, typ, init = s
            ct = self.ctype(typ) if typ is not None else "int64_t"
            if typ is not None:
                types[name] = typ
            const = ""  # bindings are not const C objects in the spike; immutability is checked later
            expr = self.expr_c(init, types)
            if kind == "const" and typ is None:
                pass
            return [f"{pad}{const}{ct} {name} = {expr};"]
        if k == "return":
            if s[1] is None:
                return [f"{pad}return;"]
            return [f"{pad}return {self.expr_c(s[1], types)};"]
        if k == "while":
            cond = self.expr_c(s[1], types)
            return [f"{pad}while ({cond}) {{"] + self.stmts(s[2], types, indent + 1) + [f"{pad}}}"]
        if k == "if":
            cond = self.expr_c(s[1], types)
            lines = [f"{pad}if ({cond}) {{"] + self.stmts(s[2], types, indent + 1)
            if s[3] is not None:
                lines += [f"{pad}}} else {{"] + self.stmts(s[3], types, indent + 1)
            return lines + [f"{pad}}}"]
        if k == "unsafe":
            return [f"{pad}{{"] + self.stmts(s[1], types, indent + 1) + [f"{pad}}}"]
        if k == "match":
            scrut = self.expr_c(s[1], types)
            lines = [f"{pad}switch ({scrut}) {{"]
            for pat, body in s[2]:
                if pat[0] == "default":
                    lines.append(f"{pad}default: {{")
                else:
                    lines.append(f"{pad}case {pat[1]}: {{")
                lines += self.stmts(body, types, indent + 1)
                lines.append(f"{pad}    break;")
                lines.append(f"{pad}}}")
            return lines + [f"{pad}}}"]
        if k == "assign":
            return [f"{pad}{self.expr_c(s[2], types)} {s[1]} {self.expr_c(s[3], types)};"]
        if k == "expr":
            return [f"{pad}{self.expr_c(s[1], types)};"]
        raise SyntaxError(f"cannot lower statement {s!r}")

    def fn_c(self, item):
        _, name, params, ret, body, is_unsafe = item
        types = {}
        plist = []
        if name == "main":
            # spec 2.3: fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 lowers to int main(int, char **)
            plist = ["int32_t argc", "char **argv_c"]
            # the slice's element is ptr u8 at the SafeC level; C holds it as char *
            types["argc"] = ("name", "i32")
            types["argv"] = ("slice_of", ("ctor", "ptr", [("type", ("name", "u8"))]))
            pre = ["    slice_uint8_t_ptr_argv argv_s_unused;"]
            # argv: slice(_, ptr u8) has elements of type uint8_t *; its storage is argv_c (char **)
            pre = [f"    {self.slice_struct_name('uint8_t *')} argv = {{ (uint8_t **)argv_c, (uint64_t)argc }};"]
            types["argv"] = ("slice_of", ("name", "u8"))
            head = f"int {name}({', '.join(plist)})"
            return [head + " {"] + pre + self.stmts(body, types, 1) + ["}"]
        for pname, pt in params:
            if pt[0] == "lifetime":
                continue
            types[pname] = pt
            plist.append(f"{self.ctype(pt)} {pname}")
        for pname, pt in params:
            if pt[0] == "lifetime":
                continue
        head = f"{self.ctype(ret)} {name}({', '.join(plist) if plist else 'void'})"
        return [head + " {"] + self.stmts(body, types, 1) + ["}"]


def lower_program(items):
    low = Lower()
    for it in items:
        if it[0] == "struct":
            low.structs[it[1]] = it[2]
    out = []
    out.append("/* generated by safec_spike.py from examples/cat.sc; throwaway */")
    out.append("#include <stdio.h>")
    out.append("#include <stdint.h>")
    out.append("#include <stdbool.h>")
    out.append("#include <stdlib.h>")
    out.append("#include <string.h>")
    out.append("#include <errno.h>")
    out.append("#include <unistd.h>")
    out.append("#include <fcntl.h>")
    out.append("")
    for it in items:
        if it[0] == "struct":
            out.append(f"typedef struct {it[1]} {it[1]};")
    out.append("")
    # consts first (they become #defines for array lengths)
    for it in items:
        if it[0] == "const":
            _, name, typ, e = it
            out.append(f"#define {name} ({low.expr_c(e, {})})")
    out.append("")
    body_lines = []
    decls = []
    body_lines.append("static void report_c(const uint8_t *name) {")
    body_lines.append('    fprintf(stderr, "cat: %s: %s\\n", (const char *)name, strerror(errno));')
    body_lines.append("}")
    body_lines.append("")
    for it in items:
        if it[0] == "struct":
            _, name, fields = it
            lines = [f"struct {name} {{"]
            for fname, ft in fields:
                lines.append(f"    {low.ctype(ft) if ft[0] != 'array_of' else low.ctype(ft[2]) + ' ' + fname + '[' + low.expr_c(ft[1], {}) + ']'}" + ("" if ft[0] == "array_of" else f" {fname};"))
            # fix up: arrays need the name after the brackets
            fixed = []
            for ln in lines:
                fixed.append(ln)
            body_lines.append("\n".join(fixed[:1] + [
                ("    " + (low.ctype(ft[2]) + " " + fname + "[" + low.expr_c(ft[1], {}) + "];")
                 if ft[0] == "array_of" else
                 "    " + low.ctype(ft) + " " + fname + ";")
                for fname, ft in fields]) + "\n};")
            body_lines.append("")
        if it[0] == "extern":
            _, name, params, ret, _unsafe = it
            plist = [f"{low.ctype(pt)} {pn}" for pn, pt in params if pt[0] != "lifetime"]
            low.fn_ret[name] = ret
            if name != "report_c":
                decls.append(f"/* extern: {name} */")
    for it in items:
        if it[0] == "fn":
            body_lines.extend(low.fn_c(it))
            body_lines.append("")
    slice_decls = low.emit_slices()
    # slice struct typedefs must precede use; emit them before the function bodies
    out_text = "\n".join(out + slice_decls + [""] + body_lines + decls)
    return out_text


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    src = open(sys.argv[1]).read()
    items = Parser(lex(src)).program()
    c = lower_program(items)
    open(sys.argv[2], "w").write(c + "\n")
    print(f"wrote {sys.argv[2]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
