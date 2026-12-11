// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/gcc_diag-11.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -Wformat -Wformat-diag; exercises GCC
// c-note: diagnostic-format hygiene warnings (whitespace, control
// c-note: and non-graph characters, punctuation balance, quoting,
// c-note: unquoted keywords/identifiers/options/operators, bad
// c-note: words/contractions, quoted directives) across the raw and
// c-note: normal diag entry points. SafeC has no GCC attributes, no
// c-note: __VA_ARGS__ (ATTR is resolved by hand), no #pragma GCC
// c-note: diagnostic push/pop (dropped; the suppressed calls are
// c-note: kept) and no format checking, so the raw functions
// c-note: become bodiless void variadic extern "C" fns and every
// c-note: call is kept, the warned-about forms type-checking as
// c-note: written. The dummy typedef types are named structs (tree
// c-note: is ptr tree_node, the forward-declared union; gimple is
// c-note: an empty struct kept by name) and the global
// c-note: __gcc_host_wide_int__ typedef is a type alias. C octal
// c-note: escapes that SafeC rejects (\1, \a, \b, \f, \v, \374-
// c-note: style \376/\377) become \x01/\x07/\x08/\x0c/\x0b/\xfe/
// c-note: \xff with the same values; \n/\r/\t stay. The
// c-note: (void)&t;(void)&gc; lines are dropped (SafeC params need
// c-note: no such silencing). main is added (compile-only C file,
// c-note: no main).
extern "C" {
    fn diag_raw(fmt: ptr const c_char, ...) -> void;
    fn cdiag_raw(fmt: ptr const c_char, ...) -> void;
    fn tdiag_raw(fmt: ptr const c_char, ...) -> void;
    fn cxxdiag_raw(fmt: ptr const c_char, ...) -> void;
    fn diag(fmt: ptr const c_char, ...) -> void;
    fn cdiag(fmt: ptr const c_char, ...) -> void;
    fn tdiag(fmt: ptr const c_char, ...) -> void;
    fn cxxdiag(fmt: ptr const c_char, ...) -> void;
}
type __gcc_host_wide_int__ = c_longlong;
type tree = ptr tree_node;
struct gimple {
    x: i32,
}
union tree_node {
    x: i32,
}
fn test_diag_raw(t: ptr tree_node, gc: ptr gimple) -> void {
    var estr: str = "";
    diag_raw("a  b");
    diag_raw("newline\n");
    diag_raw("lone period.");
    diag_raw("multiple punctuators: !!!");
    diag_raw("unbalanced paren (");
    diag_raw("keyword alignas and identifier_with_underscores");
    diag_raw("disable __builtin_abs with the -fno-builtin-abs option");
    diag_raw("who says I can't have no stinkin' contractions? ");
    cdiag_raw("__atomic_sync (%qE) == 7???", t);
    tdiag_raw("__builtin_abs (%E) < 0!?!", t);
    cxxdiag_raw("template <> int f (%E", t);
    return;
}
fn test_cdiag_whitespace(t: ptr tree_node, gc: ptr gimple) -> void {
    var estr: str = "";
    cdiag(" a");
    cdiag("  b");
    cdiag("   c");
    cdiag("%< %>a");
    cdiag("%<  %>a");
    cdiag("a b");
    cdiag("a  b");
    cdiag("a ");
    cdiag("a  ");
    cdiag("a%< %>");
    cdiag("a%< %>%< %>");
    cdiag("a%< %> ");
    cdiag("a%< %>  %< %>");
    cdiag("a %< %>");
    cdiag("a%< %> %< %>");
    cdiag("a\x0cb");
    cdiag("a\nb");
    cdiag("a\rb");
    cdiag("a\x0bb");
    cdiag("First sentence.  And a next.");
    cdiag("First sentence.  not capitalized sentence");
    cdiag("\ta\x08    c\x0bb\n");
    return;
}
fn test_cdiag_control(t: ptr tree_node, gc: ptr gimple) -> void {
    var estr: str = "";
    cdiag("\x01");
    cdiag("a\x07b");
    cdiag("a\x08b");
    return;
}
fn test_cdiag_punct(t: ptr tree_node, gc: ptr gimple, i: i32) -> void {
    var estr: str = "";
    cdiag(".abc");
    cdiag("abc;");
    cdiag("This is a full sentence.");
    cdiag("Capitalized sentence (with a parethetical note).");
    cdiag("Not a full sentence;");
    cdiag("Neither is this one, ");
    cdiag("this message...");
    cdiag("...continues here");
    cdiag("but...not here");
    cdiag("null argument where non-null required (argument %i)", i);
    cdiag("null (argument %i) where non-null required", i);
    cdiag("(see what comes next)");
    cdiag("candidates are:");
    cdiag("candidates are::");
    cdiag("C++ is cool");
    cdiag("this is c++");
    cdiag("you can do this in C++ but not in C");
    cdiag("G++ rocks");
    cdiag("this is accepted by g++");
    cdiag("valid in G++ (or g++) but not in gcc");
    cdiag("found a bug (here):");
    cdiag("because of another bug (over there); fix it");
    cdiag("found foo (123): go look at it");
    cdiag("missed bar (abc); will try harder next time");
    cdiag("expected this (or that), got something else (or who knows what)");
    cdiag("hmmm (did you really mean that?)");
    cdiag("error (did you mean %<foo()%>?)");
    cdiag("did you mean this (or that)?");
    cdiag("or this or the other)?");
    cdiag("## Heading");
    cdiag("## %s ##", "1");
    cdiag("#1 priority");
    cdiag("priority #2");
    cdiag("\"quoted\"");
    cdiag("\"quoted\" string");
    cdiag("this is a \"string in quotes\"");
    cdiag("\"missing closing quote");
    cdiag("bad version : 1");
    cdiag("problem ; fix it");
    cdiag("End . not.");
    cdiag("it is bad, very bad");
    cdiag("say what ?");
    cdiag("1 / 2");
    cdiag("2 + 3");
    cdiag("2 - 3");
    return;
}
fn test_cdiag_punct_balance(t: ptr tree_node, gc: ptr gimple) -> void {
    var estr: str = "";
    cdiag("a < b");
    cdiag("must be > 0");
    cdiag("f()");
    cdiag("g(1)");
    cdiag("(");
    cdiag("()");
    cdiag(")");
    cdiag("f()g");
    cdiag("illegal operand (1)");
    return;
}
fn test_cdiag_nongraph(t: ptr tree_node, gc: ptr gimple) -> void {
    var estr: str = "";
    cdiag("a\xfeb");
    cdiag("a\xffb");
    return;
}
fn test_cdiag_attribute(t: ptr tree_node, gc: ptr gimple) -> void {
    var estr: str = "";
    cdiag("attribute foo");
    cdiag("this is attribute bar");
    cdiag("bad __attribute bar");
    cdiag("__attribute__ (foobar) bad");
    cdiag("__attribute__ ((foobar))");
    cdiag("__attribute__ (xxx))");
    cdiag("__attribute__ ((yyy)))");
    cdiag("__attribute__ ((zzz)");
    cdiag("__attribute__ (((");
    return;
}
fn test_cdiag_builtin(t: ptr tree_node, gc: ptr gimple) -> void {
    var estr: str = "";
    cdiag("__builtin_abort");
    cdiag("in __builtin_trap");
    cdiag("__builtin_xyz bites");
    cdiag("__builtin____with____lots__of__underscores");
    return;
}
fn test_cdiag_option(t: ptr tree_node, gc: ptr gimple) -> void {
    var estr: str = "";
    cdiag("%<-Wall%>");
    cdiag("use option %<-Wextra%> to enable additinal warnings");
    cdiag("-O2 is fast");
    cdiag("but -O3 is faster");
    cdiag("get --help");
    cdiag("enable -m32");
    cdiag("value is -12");
    cdiag("foo-O2");
    cdiag("a-W");
    return;
}
fn test_cdiag_keyword(t: ptr tree_node, gc: ptr gimple) -> void {
    var estr: str = "";
    cdiag("alignasi");
    cdiag("malignofer or alignofus");
    cdiag("use alignof");
    cdiag("or _Alignof");
    cdiag("_Pragma too");
    cdiag("a #error directive");
    cdiag("#include file");
    cdiag("but #pragma foobar");
    cdiag("pragma foobar is okay");
    cdiag("or even # pragma is fine");
    cdiag("const function");
    cdiag("const-qualified variable");
    cdiag("a const %qD", t);
    cdiag("restrict %qE", t);
    cdiag("volatile %qT", t);
    cdiag("const %qD and restrict %qE or volatile %qT", t, t, t);
    cdiag("an offsetof here");
    cdiag("sizeof x");
    cdiag("have typeof");
    cdiag("break rules");
    cdiag("if we continue by default for a short while else do nothing");
    cdiag("register a function for unsigned extern to void const reads");
    cdiag("or volatile access");
    return;
}
fn test_cdiag_operator(t: ptr tree_node, gc: ptr gimple) -> void {
    var estr: str = "";
    cdiag("x != 0");
    cdiag("logical &&");
    cdiag("+= operator");
    cdiag("a == b");
    cdiag("++a");
    cdiag("b--");
    cdiag("1 << 2");
    cdiag(">> here <<");
    return;
}
fn test_cdiag_type_name(t: ptr tree_node, gc: ptr gimple) -> void {
    var estr: str = "";
    cdiag("the word character should not be quoted");
    cdiag("but char should be");
    cdiag("unsigned char should be quoted");
    cdiag("but unsigned character is fine");
    cdiag("as should int");
    cdiag("and signed int");
    cdiag("and also unsigned int");
    cdiag("very long thing");
    cdiag("use long long here");
    cdiag("have a floating type");
    cdiag("found float type");
    cdiag("wchar_t is wide");
    return;
}
fn test_cdiag_identifier(t: ptr tree_node, gc: ptr gimple) -> void {
    var estr: str = "";
    cdiag("private _x ident");
    cdiag("and another __y");
    cdiag("ident z_ with trailing underscore");
    cdiag("v_ variable");
    cdiag("call foo_bar");
    cdiag("unquoted x_y ident");
    cdiag("size_t type");
    cdiag("bigger than INT_MAX");
    cdiag("quoted ident %<a_b%>");
    cdiag("another quoted identifier %<x_%> here");
    return;
}
fn test_cdiag_bad_words(t: ptr tree_node, gc: ptr gimple) -> void {
    var estr: str = "";
    cdiag("aren't you dumb?");
    cdiag("bitfields suck");
    cdiag("invalid bitfield");
    cdiag("bad builtin function");
    cdiag("bad builtin function");
    cdiag("builtin function x");
    cdiag("builtin functions disabled");
    cdiag("enable builtin functions");
    cdiag("you can't do that");
    cdiag("you can%'t do that");
    cdiag("Can%'t touch this.");
    cdiag("can%'");
    cdiag("can%' whatever");
    cdiag("on the commandline");
    cdiag("command line option");
    cdiag("it mustn't be");
    cdiag("isn't that silly?");
    cdiag("can not do this");
    cdiag("you can not");
    cdiag("Mising arg.");
    cdiag("2 args: a and b");
    cdiag("arg 1");
    cdiag("Args are wrong.");
    cdiag("bad arg");
    cdiag("two args");
    cdiag("args 1 and 2");
    cdiag("Reg A");
    cdiag("regs A and B");
    cdiag("no regs");
    cdiag("gulmarg and balfarg");
    cdiag("ademargs or toshargs");
    cdiag("talk to Greg");
    cdiag("prepreg is a fabric");
    cdiag("there are dregs in my wine");
    return;
}
fn test_cdiag_directive(t: ptr tree_node, gc: ptr gimple) -> void {
    var estr: str = "";
    cxxdiag("%<%s%>", raw_ptr(estr) as ptr const c_char);
    cdiag("\"%s\"", raw_ptr(estr) as ptr const c_char);
    cdiag("%<'%>");
    cdiag("%<\"%>");
    cdiag("%<<%>");
    cdiag("%<>%>");
    cdiag("%<(%>");
    cdiag("%<)%>");
    cdiag("%<[%>");
    cdiag("%<]%>");
    cdiag("%<'%> %<\"%> %<>%> %<<%> %<)%> %<(%> %<]%> %<[%>");
    return;
}
fn main() -> i32 {
    return 0;
}
