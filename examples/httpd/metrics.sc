// metrics.sc: atomic request/connection counters and JSON rendering.
// 100% safe SafeC.
use text = include(std/str.sc);
use cw = include("sync_support.sc");
use u = include("http/util.sc");

pub struct Metrics {
    pub connections_total: cw.CounterU64,
    pub connections_active: cw.CounterU64,
    pub requests_total: cw.CounterU64,
    pub bytes_in: cw.CounterU64,
    pub bytes_out: cw.CounterU64,
    pub errors_total: cw.CounterU64,
    pub shutdown_requests: cw.CounterU64,
}

pub fn Metrics.new() -> Metrics {
    return Metrics {
        connections_total: cw.CounterU64.make(0),
        connections_active: cw.CounterU64.make(0),
        requests_total: cw.CounterU64.make(0),
        bytes_in: cw.CounterU64.make(0),
        bytes_out: cw.CounterU64.make(0),
        errors_total: cw.CounterU64.make(0),
        shutdown_requests: cw.CounterU64.make(0),
    };
}

pub fn metrics_json(m: &Metrics) -> text.String {
    var out: text.String = text.String.new();
    out.push_str("{\"connections_total\":");
    u.append_u64(^out, m.connections_total.read());
    out.push_str(",\"connections_active\":");
    u.append_u64(^out, m.connections_active.read());
    out.push_str(",\"requests_total\":");
    u.append_u64(^out, m.requests_total.read());
    out.push_str(",\"bytes_in\":");
    u.append_u64(^out, m.bytes_in.read());
    out.push_str(",\"bytes_out\":");
    u.append_u64(^out, m.bytes_out.read());
    out.push_str(",\"errors_total\":");
    u.append_u64(^out, m.errors_total.read());
    out.push_str(",\"shutdown_requests\":");
    u.append_u64(^out, m.shutdown_requests.read());
    out.push_str("}");
    return out;
}
