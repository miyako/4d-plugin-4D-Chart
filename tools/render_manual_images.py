#!/usr/bin/env python3
"""Render the user manual's pictures of charts and of the editor with the plugin itself.

- docs/manual/images/editor: screenshots of the interactive editor (menus, panels, rulers,
  text editing, button mode), drawn by the plugin's own editor and renderer through the
  manual_screens program (Chart/tests/manual_screens.cpp).
- docs/manual/images/charts: the charts of the manual's code samples, written by the samples
  themselves: the test project's manual_images method runs them in tool4d.

Build the plugin first (cmake --build Chart/build). Fonts come from the machine, so pictures made
on another system can differ slightly. The chapter illustrations (images/art, images/diagrams)
are not made here; see images/manifest.json."""

import argparse
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGES = ROOT / "docs" / "manual" / "images"
BUILD = ROOT / "Chart" / "build"
PROJECT = ROOT / "Chart" / "Chart-test" / "Project" / "Chart.4DProject"
DEFAULT_TOOL4D = "/Applications/4D 21.3 LTS (100719)/tool4d.app/Contents/MacOS/tool4d"


def run(command, **kwargs):
    print("+", " ".join(str(c) for c in command), flush=True)
    return subprocess.run(command, check=True, **kwargs)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--tool4d", default=os.environ.get("TOOL4D", DEFAULT_TOOL4D), help="path of the tool4d executable")
    parser.add_argument("--skip-editor", action="store_true", help="do not render the editor screenshots")
    parser.add_argument("--skip-charts", action="store_true", help="do not run the samples in tool4d")
    args = parser.parse_args()

    if not args.skip_editor:
        run(["cmake", "--build", str(BUILD), "--target", "manual_screens", "-j", "8"])
        exe = BUILD / ("manual_screens.exe" if os.name == "nt" else "manual_screens")
        if not exe.exists():
            exe = BUILD / "Release" / "manual_screens.exe"
        out = IMAGES / "editor"
        out.mkdir(parents=True, exist_ok=True)
        run([str(exe), str(out)])

    if not args.skip_charts:
        out = IMAGES / "charts"
        out.mkdir(parents=True, exist_ok=True)
        result = run([args.tool4d, "--dataless", "--opening-mode", "interpreted", "--startup-method=manual_images",
                      f"--project={PROJECT}"], capture_output=True, text=True)
        output = result.stdout + result.stderr
        if "PASS" not in output:
            sys.exit("manual_images failed:\n" + output)
        # The print samples also write PDFs next to the pictures: keep pictures only.
        for extra in out.glob("*.pdf"):
            extra.unlink()
    print("Done. Run tools/gen_manual.py --check to verify the manual.")


if __name__ == "__main__":
    main()
