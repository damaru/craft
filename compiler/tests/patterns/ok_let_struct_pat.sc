// q: Q31 Q124
// Irrefutable struct patterns as const/var binders (ISS-706): field
// shorthand, `_` sub-patterns, `..` rest, nested struct patterns, empty
// structs, and a mutable binding of a destructured field.
struct Inner { z: i32 }
struct Request { header: i32, body: i32, inner: Inner }
struct Empty { }

fn partial(req: Request) -> i32 {
    const Request { header: _, body, .. } = req;
    return body;
}

fn mutable(req: Request) -> i32 {
    var Request { header, .. } = req;
    header = header + 1;
    return header;
}

fn nested(req: Request) -> i32 {
    const Request { inner: Inner { z }, .. } = req;
    return z;
}

fn empty(e: Empty) -> i32 {
    const Empty {} = e;
    return 0;
}

fn whole(req: Request) -> i32 {
    const Request { header, body, inner: Inner { z } } = req;
    return header + body + z;
}
