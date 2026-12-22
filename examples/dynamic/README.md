# Dynamic Craft demo

`main.craft` is a small order-processing program written as a **dynamic file**
(`pragma(dynamic);`). It uses Craft's dynamic layer, not `unsafe` or a C host
embedding layer.

What it demonstrates:

- Untyped locals and parameters default to `Dyn`.
- Nested `map{...}` and `list[...]` literals with implicit boxing.
- Dynamic indexing, nested index writes, arithmetic, comparison and truthiness.
- Iteration over a dynamic list and explicit `as_i64()`/`as_str()` unboxing.
- Calling a `Dyn` function value created with `Dyn.from_fn`.
- Gradual typing: `var static_total: i64` and `var tax: i64` stay statically
  typed after crossing out of `Dyn`.
- `std/json` parse/stringify round-tripping of the resulting `Dyn` value.

Build and run:

```sh
sh build.sh
```

Expected output ends with the serialized JSON order and exits with status `0`.
