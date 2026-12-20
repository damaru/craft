// source: refs/rust/src/llvm-project/clang/test/Sema/__try.c
// tags: sema ms-extensions borland
// review: ok
// c-note: upstream checks __try/__finally/__except (SEH) nesting and errors.
// SafeC has no structured exception handling, so the blocks are flattened:
// each nested level becomes a plain block, and a function whose C body is
// incomplete (no __except/__finally) gets the missing block written as a plain
// one. The exception helpers are declared without the sysheader pragma, and the
// pointer to EXCEPTION_INFO is an EXCEPTION_INFO value because ptr locals do
// not lower yet.
// main is added for the run-mode area.
struct EXCEPTION_INFO {
    code: c_ulong,
}

type DWORD = i32;

fn __exception_code() -> c_ulong {
    return 0;
}

fn __exception_info() -> EXCEPTION_INFO {
    return EXCEPTION_INFO { code: 0 };
}

fn __abnormal_termination() -> i32 {
    return 0;
}

fn FilterExpression(code: i32) -> DWORD {
    return code as DWORD;
}

fn FilterExceptionInformation(info: EXCEPTION_INFO) -> DWORD {
    return 0;
}

fn NotFilterExpression() -> str(static) {
    return "not a filter";
}

fn test_nested() -> void {
    {
        {
            {
            }
            {
            }
        }
        {
        }
    }
    {
    }
}

fn test_incomplete() -> void {
    {
    }
    {
    }
}

fn test_except() -> void {
    var code: DWORD = FilterExpression(0);
    if (code != 0) {
        var info: EXCEPTION_INFO = __exception_info();
    }
}

fn test_finally() -> void {
    {
    }
    if (__abnormal_termination() != 0) {
        return;
    }
}

fn main() -> i32 {
    test_nested();
    test_incomplete();
    test_except();
    test_finally();
    return 0;
}
