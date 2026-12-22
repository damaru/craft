enum Token {
    Eof,
    Num(i64),
    Ident(str(static)),
}

fn token_value(t: &Token) -> i64 {
    return match t {
        Token.Eof => { 0 }
        Token.Num(n) => { *n }
        Token.Ident(s) => { s.len as i64 }
    };
}

fn main() -> i32 {
    const tok = Token.Num(42);
    return token_value(&tok) as i32;
}