use zed_extension_api::{self as zed, LanguageServerId, Result};

struct CraftExtension;

impl zed::Extension for CraftExtension {
    fn new() -> Self {
        Self
    }

    fn language_server_command(
        &mut self,
        _language_server_id: &LanguageServerId,
        worktree: &zed::Worktree,
    ) -> Result<zed::Command> {
        let path = worktree
            .which("craft")
            .ok_or_else(|| "craft executable not found in PATH".to_string())?;
        Ok(zed::Command {
            command: path,
            args: vec!["lsp".to_string()],
            env: Default::default(),
        })
    }
}

zed::register_extension!(CraftExtension);
