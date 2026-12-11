// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/sentinel-1.c
// tags: portable needs-libc c17
// c-note: dg-do compile (-std=gnu17 -Wformat); __attribute__
// c-note: ((__sentinel__[n])) on foo1..foo10, plus execl/execlp/execle
// c-note: with __sentinel__ from <unistd.h> (not included here):
// c-note: SafeC has no attributes, so the sentinel attribute and all
// c-note: its dg-warning/dg-error/dg-message checks are dropped.
// c-note: foo1..foo10 become bodiless extern "C" variadic fns (foo4
// c-note: keeps its (ptr const c_char, c_int) prototype with no
// c-note: attribute warning; foo3 keeps () -> void as in C99 empty
// c-note: params; foo10's two-argument sentinel dg-error drops with
// c-note: the attribute). The file-scope `extern int a ATTR;` (a
// c-note: variable carrying a function attribute) becomes an
// c-note: item-level var. envp becomes an item-level var of
// c-note: ptr ptr const c_char (char *envp[]). NULL from <stddef.h>
// c-note: becomes a null-initialized ptr const c_char var (bare null
// c-note: aborts checker E399). foo1() with no arguments (dg-error
// c-note: "not enough") is dropped -- SafeC requires the named fmt
// c-note: parameter; all other bar() calls are kept verbatim with
// c-note: their sentinel warnings dropped. Integer literals pass
// c-note: bare in variadic positions -- `1 as c_int` is E314 on an
// c-note: untyped literal -- and (void*)1 goes through a c_int var
// c-note: cast to ptr void (a bare literal cast to a pointer is
// c-note: E314). main is not added: bar is the test's only function,
// c-note: as in sentinel-2.
extern "C" {
    fn execl(path: ptr const c_char, arg0: ptr const c_char, ...) -> c_int;
    fn execlp(file: ptr const c_char, arg0: ptr const c_char, ...) -> c_int;
    fn execle(path: ptr const c_char, arg0: ptr const c_char, ...) -> c_int;
    fn foo1(fmt: ptr const c_char, ...) -> void;
    fn foo2(...) -> void;
    fn foo3() -> void;
    fn foo4(fmt: ptr const c_char, a: c_int) -> void;
    fn foo5(fmt: ptr const c_char, ...) -> void;
    fn foo6(fmt: ptr const c_char, ...) -> void;
    fn foo7(fmt: ptr const c_char, ...) -> void;
    fn foo8(fmt: ptr const c_char, ...) -> void;
    fn foo9(fmt: ptr const c_char, ...) -> void;
    fn foo10(fmt: ptr const c_char, ...) -> void;
}
var a: c_int = 0;
var envp: ptr (ptr const c_char) = null;
fn bar() -> void {
    var vnull: ptr const c_char = null;
    var one: c_int = 1;
    const sa: str = "a";
    foo1(vnull);
    foo1(raw_ptr(sa) as ptr const c_char);
    foo1(raw_ptr(sa) as ptr const c_char, 1);
    foo1(raw_ptr(sa) as ptr const c_char, 0);
    foo1(raw_ptr(sa) as ptr const c_char, one as ptr void);
    foo1(raw_ptr(sa) as ptr const c_char, vnull, 1);
    foo1(raw_ptr(sa) as ptr const c_char, vnull);
    foo5(vnull);
    foo5(vnull, 1);
    foo5(raw_ptr(sa) as ptr const c_char, vnull);
    foo5(raw_ptr(sa) as ptr const c_char, vnull, 1);
    foo5(raw_ptr(sa) as ptr const c_char, 1, 2, 3, vnull);
    foo5(raw_ptr(sa) as ptr const c_char, 1, 2, vnull, 3);
    foo5(raw_ptr(sa) as ptr const c_char, 1, vnull, 2, 3);
    foo5(raw_ptr(sa) as ptr const c_char, vnull, 1, 2, 3);
    foo5(raw_ptr(sa) as ptr const c_char, 0, 1, 2, 3);
    foo6(raw_ptr(sa) as ptr const c_char, 1, vnull);
    foo6(raw_ptr(sa) as ptr const c_char, 1, vnull, 2);
    foo6(raw_ptr(sa) as ptr const c_char, 1, vnull, 2, 3);
    foo6(raw_ptr(sa) as ptr const c_char, vnull, 1, 2, 3);
    foo6(raw_ptr(sa) as ptr const c_char, vnull, 1, 2, 3, 4);
    foo6(vnull, 1, 2, 3, 4, 5);
    foo6(raw_ptr(sa) as ptr const c_char, vnull, 1, 2, 3, 4, 5);
    foo6(raw_ptr(sa) as ptr const c_char, 0, vnull, 1, 2, 3, 4, 5);
    foo6(raw_ptr(sa) as ptr const c_char, 0, 1, 2, 3, 4, 5);
    foo6(raw_ptr(sa) as ptr const c_char, vnull, 1, 2, 3, 4, 5, 6);
    foo7(raw_ptr(sa) as ptr const c_char, 1, 2, 3, vnull);
    const ls1: str = "/bin/ls";
    execl(raw_ptr(ls1) as ptr const c_char, raw_ptr(ls1) as ptr const c_char, "-aFC");
    execl(raw_ptr(ls1) as ptr const c_char, raw_ptr(ls1) as ptr const c_char, "-aFC", 0);
    execl(raw_ptr(ls1) as ptr const c_char, raw_ptr(ls1) as ptr const c_char, "-aFC", vnull);
    const ls2: str = "ls";
    execlp(raw_ptr(ls2) as ptr const c_char, raw_ptr(ls2) as ptr const c_char, "-aFC");
    execlp(raw_ptr(ls2) as ptr const c_char, raw_ptr(ls2) as ptr const c_char, "-aFC", 0);
    execlp(raw_ptr(ls2) as ptr const c_char, raw_ptr(ls2) as ptr const c_char, "-aFC", vnull);
    const dot: str = ".";
    execle(raw_ptr(ls2) as ptr const c_char, raw_ptr(ls2) as ptr const c_char, "-aFC", raw_ptr(dot) as ptr const c_char, envp);
    execle(raw_ptr(ls2) as ptr const c_char, raw_ptr(ls2) as ptr const c_char, "-aFC", raw_ptr(dot) as ptr const c_char, 0, envp);
    execle(raw_ptr(ls2) as ptr const c_char, raw_ptr(ls2) as ptr const c_char, "-aFC", raw_ptr(dot) as ptr const c_char, vnull, envp);
    return;
}
