# Security Policy

## Reporting a vulnerability

If you discover a security issue in this repository — including in the
JUCE Docs MCP server, the build/installer scripts, or example plugins —
please report it privately rather than opening a public issue.

Use GitHub's [private vulnerability reporting](https://docs.github.com/en/code-security/security-advisories/guidance-on-reporting-and-writing-information-about-vulnerabilities/privately-reporting-a-security-vulnerability)
on this repository, or open a draft security advisory.

We aim to acknowledge reports within 7 days.

## Scope

In scope:
- Code execution risks in `.mcp-servers/juce-docs/`
- Build script issues in `scripts/`
- GitHub Actions workflow issues in `.github/workflows/`
- Example plugin code under `plugins/`

Out of scope:
- Vulnerabilities in JUCE itself — report those upstream at
  https://github.com/juce-framework/JUCE
- Vulnerabilities in third-party npm dependencies — report to the
  upstream maintainer; we will update the pin when a fix lands.

## What this repo executes on your machine

Opening this repo does not start anything by itself. The optional JUCE Docs
MCP server only runs if you copy `.mcp.example.json` to `.mcp.json`; it is a
local Node.js process that fetches and parses HTML from docs.juce.com.
Review `.mcp-servers/juce-docs/juce-docs-mcp-server/src/` before turning it
on if you do not trust the source you got this repo from.

Building a plugin runs CMake, which reads `juce-setup.cmake`. When the
`JUCE/` folder is empty, that file downloads a pinned JUCE commit from
github.com and checks its SHA-256 before using it. CI downloads pluginval
from Tracktion's official GitHub release and checks its SHA-256 too.

`.claude/settings.json` pre-approves only configuring, building and testing
a plugin. Everything else, including git pushes and deleting files, still
asks first.
