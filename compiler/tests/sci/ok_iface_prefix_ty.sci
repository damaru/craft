(sci 3)
(@unit
  (unit "ok_iface_prefix_ty.craft" (src "e6ebd7c604c1ea7d5599eefe5ba643d0931ab7063edbe1612f21d1a626bcdd59") (provided no) (dynamic no))
)
(@config
  (config (hash "21317997b78723dee9c56202dc95f6a2b26e70d459c8e3ae662fd6b8017ecf7a") (kv "cc" "family=unknown\nmacro=\nversion=unknown\n") (kv "fp-flags" "fp=strict\n") (kv "test" "no") (target "host") (test no) (dynamic no))
)
(@imports)
(@decls
  (struct pub P (pragmas) (generics) (field pub p (ty (ctor ptr (ctor const (prim c_char))))) (field pub shared (ty (ctor ref (prim i32)))) (field pub exclusive (ty (ctor mut (prim i32)))) (field pub owned (ty (ctor own (prim u8)))))
  (fn pub first (generics) (params (param x (ctor ptr (ctor const (prim c_char))))) (ret (ctor ptr (ctor const (prim c_char)))) (flags))
)
(@cexports
  (cexport P struct "sc_U18ok_iface_prefix_tyU5craftT1P" pub)
  (cexport first fn "sc_U18ok_iface_prefix_tyU5craftF5first" pub)
)
(@laws
  (prelude-sha256 "8b8ffbb61f52011dbefc2caf5856fa6d57291be667706343dd73ee6b641d0151")
)
