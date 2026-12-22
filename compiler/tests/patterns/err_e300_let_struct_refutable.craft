// expect: E300 line 8 col 11
// q: Q31
// A refutable field sub-pattern inside a struct binder is E300, as for a
// tuple binder: a const/var binding needs an irrefutable pattern.
struct Request { header: i32, body: i32 }

fn f(req: Request) -> i32 {
    const Request { header: _, body: 0 } = req;
    return 0;
}
