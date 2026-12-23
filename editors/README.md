# Editor support for Craft

Editor integrations for the Craft language live here. All three use the
compiler's stdio language server (`craft lsp`) and formatter (`craft fmt`).

| Editor | Path | What is included |
|---|---|---|
| Neovim | [`nvim/`](nvim/) | ftdetect, syntax, indent, ftplugin, LSP autostart, `:CraftFormat`, `:CraftRestart` |
| VS Code | [`vscode/`](vscode/) | TextMate grammar, language configuration, dependency-free LSP client |
| Zed | [`zed/`](zed/) | Extension scaffold (`craft lsp`), language config, highlight queries |

## Common requirements

Install the Craft compiler on `PATH` and verify the server:

```sh
craft --version
craft lsp   # JSON-RPC 2.0 over stdio; exits on EOF
```

`craft lsp` implements diagnostics, hover, definition, document symbols,
completion, references, rename, inlay hints, and formatting over JSON-RPC 2.0.
For formatting from an editor that does not use the LSP formatting request:

```sh
craft fmt --stdin < file.craft > formatted.craft
craft fmt --check file.craft
```

## Keywords and syntax

The syntax definitions cover the prelude and declaration keywords (`fn`, `pub`,
`const`, `var`, `struct`, `enum`, `union`, `type`, `requirement`, `satisfy`,
`where`, `lifetime`, `theorem`, `law`, `satisfy`, `derive`, `comptime`),
comments (`//`, `///`, `//!`, `/* */`), strings (including raw strings), chars,
numbers, durations, `$splice` tokens, and the standard primitive and prelude
types.

## Install notes

- Neovim: `set runtimepath+=/path/to/safec/editors/nvim`
- VS Code: copy `editors/vscode` into your extensions directory or open it as a
  development extension.
- Zed: install `editors/zed` as a dev extension, or use the `lsp` snippet in
  `editors/zed/README.md`.
