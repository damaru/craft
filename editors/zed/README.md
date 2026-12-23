# Zed support for Craft

This directory contains a Zed extension scaffold:

- `extension.toml` declares the Craft language and pins a tree-sitter grammar.
- `languages/craft/config.toml` associates `.craft` files and brackets/comments.
- `languages/craft/highlights.scm` adds Craft keywords and types on top of the
  C-shaped grammar.
- `src/craft.rs` launches `craft lsp` when Zed starts the language server.

## Using the extension

Symlink or copy this directory as a dev extension in Zed:

```
zed: extensions -> Install Dev Extension -> editors/zed
```

Requires `craft` on `PATH` (or `zed`'s worktree environment). For a lightweight
setup without the extension, add the language server manually in `settings.json`:

```json
{
  "lsp": {
    "craft": {
      "binary": { "path": "craft", "arguments": ["lsp"] }
    }
  },
  "languages": {
    "Craft": { "format_on_save": "on" }
  }
}
```
