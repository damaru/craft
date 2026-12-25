# Embedded Scripting Example (`std/vm`)

Demonstrates embedding Craft's safe bytecode VM (`std/vm`) in a host application:

- Loading an external dynamic Craft script (`rules.craft`) at runtime with `Vm.load_file`
- Exposing explicit host capabilities (`host.tax_rate`, `host.log`) via the auto-unboxing `vm.register(^engine, "name", fn_name)` macro (deduces parameter and return types automatically, including `void`; `Vm.register_raw` is available for raw `[]Dyn` handlers)
- Calling script functions with zero boilerplate using comptime macros:
  - `vm.call_as(RetTy, ^v, &md, "fn_name", args...)`
  - `vm.invoke(^v, &md, "fn_name", args...)`
  - `vm.eval_as(RetTy, ^v, "fn main() { ... }")`
- Enforcing fuel limits (`Limits.max_steps`) and containing runtime traps without crashing the host.

## Build & Run

```sh
craft build examples/scripting/main.craft -o /tmp/craft_scripting
/tmp/craft_scripting
```
