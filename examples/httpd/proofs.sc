// proofs.sc: pure model functions, contracts, laws and tested theorems for
// the HTTP core invariants (parser bounds/progress, router specificity and
// response framing). 100% safe SafeC; no stdlib imports so the proof checker
// can run on this unit alone with --proof-report.

pub fn parser_progress(head_len: u16, buf_len: u16) -> bool {
    return head_len > 0 && head_len <= buf_len;
}

pub fn parser_progress_step(buf_len: u16, head_len: u16) -> bool
    requires(head_len <= buf_len)
    ensures((r) => { return r == parser_progress(head_len, buf_len); }) by runtime
{
    return head_len > 0;
}

pub fn route_score(literals: u8, params: u8) -> u8 {
    return literals * 2 + params;
}

pub fn response_has_framing(chunked: bool, content_length: u64, body_len: u64) -> bool {
    if chunked { return true; }
    return content_length == body_len;
}

pub fn framing_invariant(chunked: bool, content_length: u64, body_len: u64) -> bool
    ensures((r) => { return r == response_has_framing(chunked, content_length, body_len); }) by runtime
{
    if chunked { return true; }
    return content_length == body_len;
}

pub requirement Bound(T: type) {
    fn bound(self: ref(T)) -> u8;
    law bounded(x: &T) -> bound(x) <= 16;
}

pub struct Tiny {
    pub n: u8,
}

pub fn tiny_bound(self: ref(Tiny)) -> u8 {
    return self.n;
}

satisfy Bound(Tiny) {
    const bound = tiny_bound;
    law bounded by test(sample(64));
}

theorem score_zero_params(x: u8) -> eq(u8, route_score(x, 0), x * 2) by test(all());
theorem score_literal_priority(x: u8, p: u8) -> eq(u8, route_score(x + 1, p), route_score(x, p) + 2) by test(sample(64));
theorem parser_head_progress(head_len: u8, buf_len: u8) -> !(head_len > 0 && head_len <= buf_len) || parser_progress(head_len, buf_len) by test(all());
