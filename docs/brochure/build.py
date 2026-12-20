#!/usr/bin/env python3
"""Builds the 4D Chart brochure: docs/brochure/4D-Chart-brochure.pdf (A4).

  python3 docs/brochure/build.py                 # the PDF, from the committed images
  python3 docs/brochure/build.py --shots         # first re-render the product images
  python3 docs/brochure/build.py --preview       # also write page PNGs to .build/preview

--shots configures and builds shots/ (a small program linked against the plugin's chart core,
Skia renderer and Dear ImGui editor) in .build/shots, and runs it to write images/product.
It needs the repository's submodules and CMake; --skia-archives reuses already downloaded
skia-pack archives (for example Chart/build/_deps/skia-archives).

The PDF is printed by headless Chrome or Chromium (--chrome, or $CHROME, or the usual
install locations). --preview needs pdftoppm (Poppler).
"""
import argparse
import os
import platform
import re
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
BUILD = HERE / ".build"
PRODUCT = HERE / "images" / "product"
PDF = HERE / "4D-Chart-brochure.pdf"

CHROME_CANDIDATES = [
    "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome",
    "/Applications/Chromium.app/Contents/MacOS/Chromium",
    r"C:\Program Files\Google\Chrome\Application\chrome.exe",
    r"C:\Program Files (x86)\Google\Chrome\Application\chrome.exe",
]


def find_chrome(explicit):
    for c in [explicit, os.environ.get("CHROME")]:
        if c:
            return c
    for name in ("google-chrome", "google-chrome-stable", "chromium", "chromium-browser", "chrome"):
        found = shutil.which(name)
        if found:
            return found
    for c in CHROME_CANDIDATES:
        if Path(c).exists():
            return c
    sys.exit("Chrome or Chromium not found: pass --chrome or set CHROME")


def shots(skia_archives):
    out = BUILD / "shots"
    configure = ["cmake", "-S", str(HERE / "shots"), "-B", str(out), "-DCMAKE_BUILD_TYPE=Release"]
    if platform.system() == "Darwin":
        configure.append(f"-DCMAKE_OSX_ARCHITECTURES={platform.machine()}")
    if skia_archives:
        configure.append(f"-DSKIA_ARCHIVE_DIR={Path(skia_archives).resolve()}")
    subprocess.run(configure, check=True)
    subprocess.run(["cmake", "--build", str(out), "--target", "brochure_shots", "--config", "Release",
                    "--parallel"], check=True)
    exe = next(p for p in [out / "brochure_shots", out / "Release" / "brochure_shots.exe",
                           out / "brochure_shots.exe"] if p.exists())
    if PRODUCT.exists():
        shutil.rmtree(PRODUCT)
    PRODUCT.mkdir(parents=True)
    subprocess.run([str(exe), str(PRODUCT)], check=True)


def pdf(chrome):
    BUILD.mkdir(exist_ok=True)
    tmp = BUILD / "brochure.pdf"
    tmp.unlink(missing_ok=True)
    subprocess.run([chrome, "--headless=new", "--disable-gpu", "--no-first-run", "--no-default-browser-check",
                    f"--user-data-dir={BUILD / 'chrome-profile'}", "--allow-file-access-from-files",
                    "--no-pdf-header-footer", "--virtual-time-budget=10000", "--run-all-compositor-stages-before-draw",
                    f"--print-to-pdf={tmp}", (HERE / "index.html").as_uri()],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if not tmp.exists() or tmp.stat().st_size < 10000:
        sys.exit("Chrome wrote no PDF")
    shutil.move(str(tmp), PDF)
    print(f"{PDF.relative_to(HERE.parent.parent)}: {pages(PDF)} pages, {PDF.stat().st_size // 1024} KB")


def pages(path):
    return len(re.findall(rb"/Type\s*/Page(?![a-zA-Z])", path.read_bytes()))


def preview():
    folder = BUILD / "preview"
    if folder.exists():
        shutil.rmtree(folder)
    folder.mkdir(parents=True)
    subprocess.run(["pdftoppm", "-r", "110", "-png", str(PDF), str(folder / "page")], check=True)
    print(f"previews in {folder}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--shots", action="store_true", help="re-render the product images first")
    parser.add_argument("--skia-archives", help="folder of pre-downloaded skia-pack archives")
    parser.add_argument("--chrome", help="Chrome or Chromium executable")
    parser.add_argument("--preview", action="store_true", help="write page PNGs to .build/preview")
    args = parser.parse_args()
    if args.shots or not PRODUCT.exists():
        shots(args.skia_archives)
    pdf(find_chrome(args.chrome))
    if args.preview:
        preview()


if __name__ == "__main__":
    main()
