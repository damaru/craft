// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20071030-1.c
// tags: portable c89 needs-libc
// c-note: typedef names become SafeC type names (entity_state_t ->
// c-note: EntityState, packet_entities_t -> PacketEntities,
// c-note: client_frame_t -> ClientFrame, sv_client_state_t -> SvState,
// c-note: client_t -> Client); the register frame-pointer walk becomes
// c-note: an index loop over frames[0..64]; ping /= count and the final
// c-note: float-to-int return conversion are explicit casts; memset
// c-note: comes from cinclude <string.h>.
use strs = cinclude("string.h");
struct EntityState {
    colormod: c_uchar,
}
struct PacketEntities {
    num_entities: i32,
    entities: ptr EntityState,
}
struct ClientFrame {
    senttime: f64,
    ping_time: f32,
    entities: PacketEntities,
}
enum SvState {
    cs_free,
    cs_server,
    cs_zombie,
    cs_connected,
    cs_spawned,
}
struct Client {
    state: SvState,
    ping: i32,
    frames: [64]ClientFrame,
}
extern "C" {
    fn abort() -> void;
}
fn CalcPing(cl: ptr Client) -> i32 {
    var ping: f32 = 0.0;
    unsafe {
        if ((*cl).state == SvState.cs_server) {
            return (*cl).ping;
        }
        var count: i32 = 0;
        for (var i: i32 = 0; i < 64; i += 1) {
            if ((*cl).frames[i].ping_time > 0.0) {
                ping += (*cl).frames[i].ping_time;
                count += 1;
            }
        }
        if (count == 0) {
            return 9999;
        }
        ping = ping / (count as f32);
        return (ping * (1000 as f32)) as i32;
    }
}
fn main() -> i32 {
    var cl: Client = Client {
        state: SvState.cs_free,
        ping: 0,
        frames: [ClientFrame { senttime: 0.0, ping_time: 0.0, entities: PacketEntities { num_entities: 0, entities: null } }, ..],
    };
    unsafe {
        strs.memset((&cl) as ptr void, 0, sizeof(Client));
    }
    cl.frames[0].ping_time = 1.0;
    if (CalcPing((&cl) as ptr Client) != 1000) {
        abort();
    }
    return 0;
}
