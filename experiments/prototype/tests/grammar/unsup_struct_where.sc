// expect: E499 line 2
struct Map(K: type, V: type) where Hash(K) { key: K, value: V }
