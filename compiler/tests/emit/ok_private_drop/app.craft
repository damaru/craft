pub struct App { pub n: i32 }

fn app_drop(self: ^App) -> void {
    self.n = 0;
}

satisfy Drop(App) { const drop = app_drop; }

pub fn make() -> App {
    return App { n: 1 };
}
