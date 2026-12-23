; Craft syntax highlighting over the C-shaped tree-sitter grammar.
; Keywords that are not C tokens arrive as identifiers; match them explicitly.
(comment) @comment
(string_literal) @string
(char_literal) @character
(number_literal) @number
(primitive_type) @type.builtin
(type_identifier) @type
(field_identifier) @property
(identifier) @variable

((identifier) @keyword
 (#match? @keyword "^(fn|pub|const|var|type|struct|enum|union|requirement|satisfy|extern|unsafe|comptime|macro|where|lifetime|theorem|law|requires|ensures|proof|assume|check|test|diverges|old|decreases|pragma|dynamic|by|using|provide|quote|if|else|match|when|while|for|in|select|return|break|continue|goto|defer|or|exists|forall|true|false|null)$"))

((identifier) @type.builtin
 (#match? @type.builtin "^(i8|i16|i32|i64|isize|u8|u16|u32|u64|usize|f32|f64|bool|char|void|c_char|c_schar|c_uchar|c_short|c_ushort|c_int|c_uint|c_long|c_ulong|c_longlong|c_ulonglong|c_ssize|ref|mut|own|ptr|gc|str|Option|Result)$"))

(function_declarator declarator: (identifier) @function)
(call_expression function: (identifier) @function.call)
(preproc_call) @keyword.directive
