
## requirements.md

- include(<file>) can we not have include(file) without angle brackets?
- cinclue(stdio.h) like zig
- design rules number 5 in requirements.md : safec does not accept c11 . it is a language of its own. we need to fix this. It emits to C99 (for now) and needs no more support from the system or library that is not possible with a C99 runtime.

## spec/language.md
- variadic function syntax needs to be specified
- proof syntax in a separate md
- separate borrow checker to separate md

## requirements check
- can i write a custom dsl with @macros
- can i write a custom linter 
- can i write a custom coding standards checker which enforces variable name conventions
- can i write a cyclomatic complexity analyzer and throw warnings or errors
- can i use the safec interpretter as an extension language
- can we have fully dynamic variant of the language embedded in another program (eg. like js, lua or claw) as an extension language. the host app might be C app.
