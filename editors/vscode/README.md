# VS Code support for Craft

This folder is a dependency-free VS Code extension (no npm install required).
It registers the `craft` language, a TextMate grammar, and a small built-in
JSON-RPC client that launches `craft lsp`.

## Run locally

- Open `editors/vscode` in VS Code and press `F5` (Extension Development Host).
- Or copy/symlink the folder into `~/.vscode/extensions/craft-language`.
- Ensure `craft` is on `PATH` or set `craft.executablePath` in settings.

The client provides diagnostics, hover, go-to-definition, document and
workspace symbols, completion, references, rename, inlay hints, and
`textDocument/formatting` (`Format Document` / format-on-save).
