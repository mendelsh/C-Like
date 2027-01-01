// Starts C-Like's language server (`clc -lsp`) for Zed. Which clc, in this
// order: "lsp": { "c-like": { "binary": { "path": "..." } } } in Zed's
// settings, the clc in the project's PATH.

use zed_extension_api::{self as zed, settings::LspSettings, LanguageServerId, Result};

struct CLike;

impl zed::Extension for CLike {
    fn new() -> Self {
        CLike
    }

    fn language_server_command(
        &mut self,
        id: &LanguageServerId,
        worktree: &zed::Worktree,
    ) -> Result<zed::Command> {
        let binary = LspSettings::for_worktree(id.as_ref(), worktree)
            .ok()
            .and_then(|settings| settings.binary);
        let (path, arguments) = match binary {
            Some(binary) => (binary.path, binary.arguments),
            None => (None, None),
        };
        let command = path.or_else(|| worktree.which("clc")).ok_or(
            "clc isn't in the PATH: add C-Like's build folder to it, or set \
             lsp.c-like.binary.path in Zed's settings",
        )?;
        Ok(zed::Command {
            command,
            args: arguments.unwrap_or_else(|| vec!["-lsp".to_string()]),
            env: worktree.shell_env(),
        })
    }
}

zed::register_extension!(CLike);
