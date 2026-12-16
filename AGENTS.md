# Using VST Plugin Builder with any AI agent

## First: who are you talking to?

If the person is new to coding, or just asks for help making a plugin, follow
**[START-HERE.md](START-HERE.md)**. It is the beginner path and works in any
agent that can read files and run commands, including the ChatGPT desktop app
(Codex) and the Claude desktop app. It needs no Node.js and no Homebrew. Git
is only used if the person asks for checkpoints ("Save a checkpoint of this
project"); START-HERE.md explains how.

The rest of this file is for the five-phase workflow (the long path) and for
developers. [CLAUDE.md](CLAUDE.md) has the build commands, conventions and
project layout; they apply to every agent.

## The five phases

The instructions live in plain markdown:

- `prompts/dream.md`: concept exploration
- `prompts/plan.md`: DSP architecture and CMake setup
- `prompts/implement.md`: three-stage build with validation
- `prompts/deploy.md`: install to your DAW
- `prompts/installer.md`: package a signed, notarized `.pkg`
- `prompts/debug.md`: diagnose failures at any point
- `rules/juce-patterns.md`, `rules/plugin-conventions.md`, `rules/brand.md`:
  conventions the prompts refer to

Any agent that can read those files, write files and run shell commands can
drive the workflow.

**Don't guess JUCE APIs.** Check real class signatures by reading the JUCE
headers in `JUCE/modules/`, or `build/juce-<version>/modules/` in a copy that
had no JUCE folder (see `juce-setup.cmake`).

## Tested setups

| Agent | Status |
|-------|--------|
| Claude Code (terminal, or the Claude desktop app) | Most tested. Slash commands `/dream`, `/plan`, `/implement`, `/deploy`, `/installer`, `/debug` come from `.claude/skills/`. |
| ChatGPT desktop app / Codex | Reads this file. Less tested than Claude. |
| Cursor, Cline, Continue, Windsurf, Aider | Should work by pointing them at the prompt files. Not regularly tested. |

PRs adding tested support for other agents are welcome.

## Setup by agent

### Claude Code

Open the folder and run `/dream "your plugin idea"`, or just describe what you
want; beginners are routed to START-HERE.md by CLAUDE.md.

### Cursor

Create `.cursor/rules/vst-plugin-builder.mdc`:

```markdown
---
description: VST plugin development workflow
alwaysApply: true
---

If the user is new to coding, follow START-HERE.md.

Otherwise, when the user asks to build, design, plan, implement, deploy, or
package an audio plugin, follow the relevant file under `prompts/`:

- "dream" / "design" / "concept": prompts/dream.md
- "plan" / "architecture": prompts/plan.md
- "implement" / "build" / "code": prompts/implement.md
- "deploy" / "install": prompts/deploy.md
- "installer" / "package" / "ship": prompts/installer.md

Use the conventions in rules/juce-patterns.md and rules/plugin-conventions.md.
```

### Aider

```bash
aider --read START-HERE.md --read rules/juce-patterns.md --read rules/plugin-conventions.md
```

Swap in `prompts/<phase>.md` when following the five phases.

### Generic agent (Cline, Continue, Windsurf, ...)

Add `START-HERE.md` (beginners) or the relevant `prompts/*.md` and
`rules/*.md` files to the agent's context and ask it to follow them.

## Optional: JUCE Docs MCP server

`.mcp-servers/juce-docs/` contains an MCP server that looks up JUCE docs
online. It is off by default and needs Node.js. To use it, follow
`.mcp-servers/juce-docs/README.md` and copy `.mcp.example.json` to
`.mcp.json`.

## Workflow outputs

```
prompts/dream.md      -> plugins/<Name>/.ideas/{creative-brief,parameter-spec,ui-mockup-v1}.md
prompts/plan.md       -> plugins/<Name>/{CMakeLists.txt, .ideas/architecture.md, Source/*}
prompts/implement.md  -> working plugin in plugins/<Name>/build/
prompts/deploy.md     -> plugin in the DAW's plugin folders
prompts/installer.md  -> signed .pkg in plugins/<Name>/installer/
```

Resume from any phase by pointing the agent at the next prompt file with the
plugin name.
