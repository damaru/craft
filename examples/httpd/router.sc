// router.sc: typed, safe Router/Handler API with deterministic matching.
// 100% safe SafeC: no unsafe, no raw pointers, no foreign calls.
use text = include(std/str.sc);
use vec = include(std/vec.sc);
use reqm = include("http/request.sc");
use resp = include("http/response.sc");
use u = include("http/util.sc");
use sync = include(std/sync.sc);

pub requirement Handler(T: type) {
    fn handle(self: ref(T), req: &reqm.Request, params: &Params) -> resp.Response;
}

pub struct Param {
    pub name: text.String,
    pub value: text.String,
}

pub struct Params {
    pub items: vec.Vec(Param),
}

pub fn Params.make() -> Params {
    return Params { items: vec.Vec.new() };
}

pub fn Params.find(a: lifetime, self: ref(a, Params), name: str) -> Option(str(a)) {
    var i: usize = 0;
    while i < self.items.len() {
        const p: &Param = self.items.get_ref(i);
        if p.name.as_str() == name {
            return Some(p.value.as_str());
        }
        i = i + 1;
    }
    return None;
}

pub struct FnHandler {
    f: (ref(reqm.Request), ref(Params)) -> resp.Response,
}

pub fn fn_handler_handle(self: ref(FnHandler), req: &reqm.Request, params: &Params) -> resp.Response {
    return self.f(req, params);
}

satisfy Handler(FnHandler) { const handle = fn_handler_handle; }

pub struct Route {
    pub method: text.String,
    pub pattern: text.String,
    pub segments: vec.Vec(text.String),
    pub has_wildcard: bool,
    pub literal_count: usize,
    pub param_count: usize,
    pub handler: dyn_own(Handler),
    pub order: usize,
}

pub enum RouteErrKind {
    InvalidMethod,
    InvalidPattern,
    DuplicateParam,
    Conflict,
}

pub struct RouteErr {
    pub kind: RouteErrKind,
}

pub fn RouteErr.describe(self: &RouteErr) -> str(static) {
    match self.kind {
        RouteErrKind.InvalidMethod  => { return "invalid HTTP method"; }
        RouteErrKind.InvalidPattern => { return "invalid route pattern"; }
        RouteErrKind.DuplicateParam => { return "duplicate path parameter name"; }
        RouteErrKind.Conflict       => { return "conflicting route registration"; }
    }
}

pub enum DispatchErrKind {
    NotFound,
    MethodNotAllowed,
    BadRequest,
}

pub struct DispatchErr {
    pub kind: DispatchErrKind,
    pub allow: text.String,
}

pub fn DispatchErr.explain(self: &DispatchErr) -> str(static) {
    match self.kind {
        DispatchErrKind.NotFound         => { return "not found"; }
        DispatchErrKind.MethodNotAllowed => { return "method not allowed"; }
        DispatchErrKind.BadRequest       => { return "bad request"; }
    }
}

pub fn DispatchErr.status(self: &DispatchErr) -> u16 {
    match self.kind {
        DispatchErrKind.NotFound         => { return 404; }
        DispatchErrKind.MethodNotAllowed => { return 405; }
        DispatchErrKind.BadRequest       => { return 400; }
    }
}

pub struct Router {
    pub routes: vec.Vec(Route),
    next_order: usize,
}

pub fn Router.create() -> Router {
    return Router { routes: vec.Vec.new(), next_order: 0 };
}

fn valid_method(s: str) -> bool {
    if s.len == 0 { return false; }
    var i: usize = 0;
    while i < s.len {
        const c: u8 = s[i];
        if !((c >= 65 && c <= 90) || (c >= 97 && c <= 122)) { return false; }
        i = i + 1;
    }
    return true;
}

fn valid_param_name(s: str) -> bool {
    if s.len == 0 { return false; }
    var i: usize = 0;
    while i < s.len {
        const c: u8 = s[i];
        const ok: bool = (c >= 48 && c <= 57) || (c >= 65 && c <= 90)
            || (c >= 97 && c <= 122) || c == 95;
        if !ok { return false; }
        i = i + 1;
    }
    return true;
}

// Split a path/pattern on '/', skipping empty segments (so "/a/" == "/a").
fn split_segments(s: str) -> vec.Vec(text.String) {
    var out: vec.Vec(text.String) = vec.Vec.new();
    var i: usize = 0;
    while i < s.len {
        while i < s.len && s[i] == 47 { i = i + 1; }
        var pos0: usize = i;
        while i < s.len && s[i] != 47 { i = i + 1; }
        if i > pos0 {
            out.push(text.String.from_str(s[pos0..i]));
        }
    }
    return out;
}

fn parse_pattern(pat: str) -> Result((vec.Vec(text.String), bool, usize, usize), RouteErr) {
    if pat.len == 0 || pat[0] != 47 {
        return Err(RouteErr { kind: RouteErrKind.InvalidPattern });
    }
    const segs: vec.Vec(text.String) = split_segments(pat);
    var has_wild: bool = false;
    var literals: usize = 0;
    var params: usize = 0;
    var i: usize = 0;
    while i < segs.len() {
        const s: str = segs.get_ref(i).as_str();
        if s == "*" {
            if i + 1 != segs.len() || i == 0 {
                return Err(RouteErr { kind: RouteErrKind.InvalidPattern });
            }
            has_wild = true;
        } else if s[0] == 58 {
            const nm: str = s[1..s.len];
            if !valid_param_name(nm) {
                return Err(RouteErr { kind: RouteErrKind.InvalidPattern });
            }
            var j: usize = 0;
            while j < i {
                const pj: str = segs.get_ref(j).as_str();
                if pj.len > 0 && pj[0] == 58 && pj[1..pj.len] == nm {
                    return Err(RouteErr { kind: RouteErrKind.DuplicateParam });
                }
                j = j + 1;
            }
            params = params + 1;
        } else {
            if u.str_contains(s, "*") || u.str_contains(s, ":") {
                return Err(RouteErr { kind: RouteErrKind.InvalidPattern });
            }
            literals = literals + 1;
        }
        i = i + 1;
    }
    return Ok((segs, has_wild, literals, params));
}

fn same_pattern(a: &vec.Vec(text.String), b: &vec.Vec(text.String)) -> bool {
    if a.len() != b.len() { return false; }
    var i: usize = 0;
    while i < a.len() {
        if a.get_ref(i).as_str() != b.get_ref(i).as_str() { return false; }
        i = i + 1;
    }
    return true;
}

pub fn Router.register_handler(self: ^Router, method: str, pattern: str, h: dyn_own(Handler)) -> Result(void, RouteErr) {
    if !valid_method(method) {
        return Err(RouteErr { kind: RouteErrKind.InvalidMethod });
    }
    var parsed: (vec.Vec(text.String), bool, usize, usize) = (vec.Vec.new(), false, 0, 0);
    match parse_pattern(pattern) {
        Err(e) => { return Err(e); }
        Ok(v) => { parsed = v; }
    }
    const (segs, has_wild, literal_count, param_count) = parsed;
    var i: usize = 0;
    while i < self.routes.len() {
        const r: &Route = self.routes.get_ref(i);
        if r.method.as_str() == method && same_pattern(&r.segments, &segs) {
            return Err(RouteErr { kind: RouteErrKind.Conflict });
        }
        i = i + 1;
    }
    self.routes.push(Route {
        method: text.String.from_str(method),
        pattern: text.String.from_str(pattern),
        segments: segs,
        has_wildcard: has_wild,
        literal_count: literal_count,
        param_count: param_count,
        handler: h,
        order: self.next_order,
    });
    self.next_order = self.next_order + 1;
    return Ok();
}

pub fn Router.register(self: ^Router, method: str, pattern: str, f: (ref(reqm.Request), ref(Params)) -> resp.Response) -> Result(void, RouteErr) {
    const h: dyn_own(Handler) = box(FnHandler { f: f });
    return self.register_handler(method, pattern, h);
}

pub fn Router.get(self: ^Router, pattern: str, f: (ref(reqm.Request), ref(Params)) -> resp.Response) -> Result(void, RouteErr) {
    return self.register("GET", pattern, f);
}

pub fn Router.head(self: ^Router, pattern: str, f: (ref(reqm.Request), ref(Params)) -> resp.Response) -> Result(void, RouteErr) {
    return self.register("HEAD", pattern, f);
}

pub fn Router.post(self: ^Router, pattern: str, f: (ref(reqm.Request), ref(Params)) -> resp.Response) -> Result(void, RouteErr) {
    return self.register("POST", pattern, f);
}

pub fn Router.put(self: ^Router, pattern: str, f: (ref(reqm.Request), ref(Params)) -> resp.Response) -> Result(void, RouteErr) {
    return self.register("PUT", pattern, f);
}

pub fn Router.delete(self: ^Router, pattern: str, f: (ref(reqm.Request), ref(Params)) -> resp.Response) -> Result(void, RouteErr) {
    return self.register("DELETE", pattern, f);
}

// Match a route against path segments. Returns Some(params) on match.
fn match_route(r: &Route, path_segs: &vec.Vec(text.String)) -> Option(Params) {
    const fixed: usize = if r.has_wildcard { r.segments.len() - 1 } else { r.segments.len() };
    if r.has_wildcard {
        if path_segs.len() < fixed { return None; }
    } else {
        if path_segs.len() != fixed { return None; }
    }
    var params: Params = Params.make();
    var i: usize = 0;
    while i < fixed {
        const ps: str = r.segments.get_ref(i).as_str();
        const xs: str = path_segs.get_ref(i).as_str();
        if ps.len > 0 && ps[0] == 58 {
            params.items.push(Param {
                name: text.String.from_str(ps[1..ps.len]),
                value: text.String.from_str(xs),
            });
        } else if ps != xs {
            return None;
        }
        i = i + 1;
    }
    if r.has_wildcard {
        var rest: text.String = text.String.new();
        var k: usize = fixed;
        while k < path_segs.len() {
            if k > fixed { rest.push_byte(47); }
            rest.push_str(path_segs.get_ref(k).as_str());
            k = k + 1;
        }
        params.items.push(Param { name: text.String.from_str("*"), value: rest });
    }
    return Some(params);
}

// Deterministic matching: highest specificity score wins (literal segment
// counts double, parameter counts once, a trailing wildcard adds no score);
// ties are broken by registration order (earlier wins).
fn match_score(r: &Route) -> usize {
    return r.literal_count * 2 + r.param_count;
}

pub fn Router.dispatch_result(self: &Router, req: &reqm.Request) -> Result(resp.Response, DispatchErr) {
    const path_segs: vec.Vec(text.String) = split_segments(req.path.as_str());
    var best_idx: usize = self.routes.len();
    var best_score: usize = 0;
    var best_params: Params = Params.make();
    var allow: text.String = text.String.new();
    var have_allow: bool = false;
    var i: usize = 0;
    while i < self.routes.len() {
        const r: &Route = self.routes.get_ref(i);
        match match_route(r, &path_segs) {
            Some(p) => {
                const m: str = r.method.as_str();
                if !u.str_contains(allow.as_str(), m) {
                    if have_allow { allow.push_str(", "); }
                    allow.push_str(m);
                    have_allow = true;
                }
                const method_ok: bool = m == req.method.as_str()
                    || (u.str_eq_nocase(req.method.as_str(), "HEAD") && u.str_eq_nocase(m, "GET"));
                if method_ok {
                    var score: usize = match_score(r);
                    if m == req.method.as_str() { score = score + 1; }
                    if best_idx == self.routes.len() || score > best_score {
                        best_idx = i;
                        best_score = score;
                        best_params = p;
                    }
                }
            }
            None => { }
        }
        i = i + 1;
    }
    if best_idx < self.routes.len() {
        const r: &Route = self.routes.get_ref(best_idx);
        const h: dyn_ref(_, Handler) = &r.handler;
        return Ok(h.handle(req, &best_params));
    }
    if have_allow {
        return Err(DispatchErr { kind: DispatchErrKind.MethodNotAllowed, allow: allow });
    }
    return Err(DispatchErr { kind: DispatchErrKind.NotFound, allow: allow });
}

pub fn Router.dispatch(self: &Router, req: &reqm.Request) -> resp.Response {
    match self.dispatch_result(req) {
        Ok(r) => { return r; }
        Err(e) => {
            var out: resp.Response = resp.Response.text(e.status(), e.explain());
            if e.kind == DispatchErrKind.MethodNotAllowed {
                out.set_header("Allow", e.allow.as_str());
            }
            return out;
        }
    }
}

// Shared read-mostly route table: readers take a shared RwLock guard; writers
// (dynamic app registration before serving) take an exclusive guard.
pub struct SharedRouter {
    lock: sync.RwLock(Router),
}

pub fn SharedRouter.wrap(r: Router) -> SharedRouter {
    return SharedRouter { lock: sync.RwLock(Router).new(r) };
}

pub fn SharedRouter.dispatch_read(self: &SharedRouter, req: &reqm.Request) -> Result(resp.Response, DispatchErr) {
    const g = self.lock.read() or else (e) { const _ = e; return Err(DispatchErr { kind: DispatchErrKind.BadRequest, allow: text.String.new() }); };
    return g.dispatch_result(req);
}
