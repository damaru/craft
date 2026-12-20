// dispatch.sc: request dispatch with per-request timeout.
// 100% safe SafeC.
use text = include(std/str.sc);
use reqm = include("http/request.sc");
use resp = include("http/response.sc");
use rtm = include("router.sc");
use mt = include("metrics.sc");

pub fn dispatch_one(req: &reqm.Request, router: &rtm.SharedRouter, metrics: &mt.Metrics) -> resp.Response {
    if req.path.as_str() == "/metrics" && (req.method.as_str() == "GET" || req.method.as_str() == "HEAD") {
        const js: text.String = mt.metrics_json(metrics);
        return resp.Response.json(200, js.as_str());
    }
    if req.path.as_str() == "/shutdown" && req.method.as_str() == "POST" {
        const _ = metrics.shutdown_requests.add(1);
        return resp.Response.text(200, "shutting down\n");
    }
    match router.dispatch_read(req) {
        Ok(r) => { return r; }
        Err(e) => {
            var out: resp.Response = resp.Response.text(e.status(), e.explain());
            if e.kind == rtm.DispatchErrKind.MethodNotAllowed {
                out.set_header("Allow", e.allow.as_str());
            }
            return out;
        }
    }
}

pub fn dispatch_with_timeout(req: &reqm.Request, router: &rtm.SharedRouter,
                             metrics: &mt.Metrics, timeout_ms: u64) -> resp.Response {
    if timeout_ms == 0 {
        return dispatch_one(req, router, metrics);
    }
    // The timeout is enforced on a child task: a scope timeout bounds tasks
    // launched inside it (the scope body deadline is not applied to the
    // current task by the current thread binding; see PORTING-REPORT.md).
    const r: Result(resp.Response, Cancelled) = scope timeout(timeout_ms) {
        const t = start dispatch_one(req, router, metrics);
        t.join()
    };
    match r {
        Ok(v) => { return v; }
        Err(_) => { return resp.Response.text(504, "request timed out\n"); }
    }
}
