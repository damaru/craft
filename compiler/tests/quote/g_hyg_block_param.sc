// q: Q58
fn @apply(body: token) -> token {
    return quote {
        {
            const item: i32 = 1;
            $body(item)
        }
    };
}

fn main() -> i32 {
    return apply((item) => { item + 1 });
}
