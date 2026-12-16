#!/usr/bin/env python3
"""Fill an installer template with a plugin's name, version and ids.

Usage: fill-template.py xml|inno <template> <output>

Values come from the environment (PLUGIN, DISPLAY_NAME, VERSION,
COMPANY_NAME, BUNDLE_ID), never from the command line, and are escaped for
the target format, so no character in a name can break the file:
  xml   escapes & < > and quotes (macOS distribution.xml)
  inno  doubles { so Inno Setup doesn't read it as a constant (installer.iss)
Placeholders look like {{DISPLAY_NAME}}. {{PLUGIN_NAME}} is the display name,
{{OUTPUT_NAME}} the plugin folder name, {{APP_ID}} the bundle id plus ".vst3".
"""
import os
import sys
from xml.sax.saxutils import escape


def main() -> int:
    if len(sys.argv) != 4 or sys.argv[1] not in ("xml", "inno"):
        print(__doc__, file=sys.stderr)
        return 2
    mode, template_path, output_path = sys.argv[1:]

    values = {
        "DISPLAY_NAME": os.environ["DISPLAY_NAME"],
        "PLUGIN_NAME": os.environ["DISPLAY_NAME"],
        "OUTPUT_NAME": os.environ.get("PLUGIN", ""),
        "VERSION": os.environ["VERSION"],
        "COMPANY_NAME": os.environ["COMPANY_NAME"],
        "BUNDLE_ID": os.environ["BUNDLE_ID"],
        "APP_ID": os.environ["BUNDLE_ID"] + ".vst3",
    }

    def safe(value: str) -> str:
        if mode == "xml":
            return escape(value, {'"': "&quot;", "'": "&apos;"})
        return value.replace("{", "{{")

    with open(template_path, encoding="utf-8") as f:
        text = f.read()
    for key, value in values.items():
        text = text.replace("{{" + key + "}}", safe(value))
    if "{{" in text and mode == "xml":
        print("Unfilled placeholder left in " + template_path, file=sys.stderr)
        return 1
    with open(output_path, "w", encoding="utf-8") as f:
        f.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
