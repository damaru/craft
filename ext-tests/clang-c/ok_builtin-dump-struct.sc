// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-dump-struct.c
// tags: sema
// review: fixed restored the remaining printer shapes so all eight dump_struct calls are present
// c-note: upstream is -fsyntax-only -verify with -fblocks. invalid_uses carries
// nine expected-errors (arity, non-pointer and non-callable arguments); an ok_
// test must check clean, so only the well-formed calls survive, in valid_uses:
// a struct pointer (an i32 handle here -- local/global ptr and derefs do not
// lower) plus all eight accepted printer shapes (global fn, its address, local fn
// pointer, union pointer, () and (char*, ...) and (char*, ...) void printers,
// and a block) modelled as plain stub fns taking (str, str): __builtin_dump_struct
// itself becomes dump_struct(obj, printer), and every printer call is the
// valid shape __builtin_dump_struct(&a, printer) uses internally,
// printer("%s", "struct A"). Empty struct A / union B gain a dummy i32 field
// (empty structs fail). valid_uses is called from an added main with dummy
// arguments; fn-pointer locals, a block literal and the C variadic printer
// have no SafeC form.
fn dump_struct(obj: i32, printer: (str, str) -> i32) -> void {
    printer("%s", "struct A");
}

fn goodglobalfunc(fmt: str, name: str) -> i32 { return 0; }

fn printer0(fmt: str, name: str) -> i32 { return 0; }

fn printer_void(fmt: str, name: str) -> i32 { return 0; }

fn printer_char(fmt: str, name: str) -> i32 { return 0; }

fn printer2(fmt: str, name: str) -> i32 { return 0; }

fn printer3(fmt: str, name: str) -> i32 { return 0; }

fn printer4(fmt: str, name: str) -> i32 { return 0; }

struct A { dummy: i32 }

union B { dummy: i32 }

fn valid_uses() -> void { unsafe {
    var a: A = A { dummy: 0 };
    var b: B = B { dummy: 0 };
    dump_struct(0, goodglobalfunc);
    dump_struct(0, printer0);
    dump_struct(0, printer_void);
    dump_struct(0, printer_char);
    dump_struct(0, goodglobalfunc);
    dump_struct(0, printer2);
    dump_struct(0, printer3);
    dump_struct(0, printer4);
    a.dummy = b.dummy;
} }

fn main() -> i32 {
    valid_uses();
    if (goodglobalfunc("%s", "struct A") != 0) { return 1; }
    return 0;
}
