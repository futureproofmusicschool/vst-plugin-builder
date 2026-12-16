# JUCE Docs MCP server (optional)

[Model Context Protocol](https://modelcontextprotocol.io) server by
[JOS](https://github.com/josmithiii) that lets an AI agent look up JUCE class
documentation on docs.juce.com. Source: [juce-docs-mcp-server](./juce-docs-mcp-server/README.md).

## You don't need it

Nothing in this repo requires it, and the beginner path (`START-HERE.md`)
never uses it. The agent instructions tell the agent to check real JUCE class
signatures by reading the JUCE header files on disk instead:

- `JUCE/modules/` when the JUCE submodule is checked out, or
- `build/juce-<version>/modules/` after the first build of a copy that had no
  JUCE folder (see `juce-setup.cmake`).

Those headers match the exact JUCE version this repo builds with. The online
docs follow JUCE's newest code, which can differ.

It is no longer started automatically. Earlier versions of this repo started
it from `.mcp.json` whenever the folder was opened, which needed Node.js and a
build step on every machine.

## Turning it on (developers)

Needs a current Node.js (the repo's CI uses Node 24).

```bash
cd .mcp-servers/juce-docs/juce-docs-mcp-server
npm ci
npm run build
npm test        # fetches live pages from docs.juce.com
```

Then copy `.mcp.example.json` at the repo root to `.mcp.json`. Claude Code and
other MCP-aware agents will offer to start it the next time the folder is
opened. Read `src/` first if you got this repo from a source you don't trust:
it runs as a local Node.js process and fetches HTML from docs.juce.com.

Its tools are read-only: `search-juce-classes` and `get-juce-class-docs`.
