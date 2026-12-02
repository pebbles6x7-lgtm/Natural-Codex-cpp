"""Builds the hand-in archive: Projet.zip containing the tracked sources only.

Nothing is copied from the working tree, so build output, the replay log, the card
art and the course material cannot leak in by accident: the archive is exactly what
git knows about, plus the report and the video if they are sitting in dist/.
"""

import os
import shutil
import subprocess
import sys
import tempfile
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
DIST = os.path.join(REPO, "dist")
ARCHIVE = os.path.join(DIST, "Projet.zip")

# Files the brief asks for but that git must not carry (binaries, media).
EXTRAS = [
    ("RAPPORT.pdf", "Projet/RAPPORT.pdf"),
    ("DEMO.mp4", "Projet/DEMO.mp4"),
]

# Paths that would be a mistake to ship.
FORBIDDEN = ("Projet/codex/bin/", "Projet/codex/obj/", "Projet/codex/replay.txt",
             "Projet/codex/assets/cards/", "Projet/reference/", "Projet/codex/AGENTS.md")


def main():
    os.makedirs(DIST, exist_ok=True)
    if os.path.exists(ARCHIVE):
        os.remove(ARCHIVE)

    subprocess.run(["git", "-C", REPO, "archive", "--format=zip", "-o", ARCHIVE,
                    "--prefix=Projet/", "HEAD"], check=True)

    with zipfile.ZipFile(ARCHIVE, "a", zipfile.ZIP_DEFLATED) as archive:
        for source, target in EXTRAS:
            path = os.path.join(DIST, source)
            if os.path.exists(path):
                archive.write(path, target)
                print("added", source)

    with zipfile.ZipFile(ARCHIVE) as archive:
        names = archive.namelist()

    problems = [name for name in names if name.startswith(FORBIDDEN)]
    if problems:
        print("forbidden entries:", *problems, sep="\n  ")
        return 1

    sources = [name for name in names if not name.endswith("/")]
    print(f"{ARCHIVE}: {len(sources)} files, {os.path.getsize(ARCHIVE)} bytes")
    for name in sources:
        print("  ", name)
    return 0


def clean_build():
    """Extracts the archive to a scratch directory and builds it there."""
    scratch = tempfile.mkdtemp(prefix="projet-")
    try:
        with zipfile.ZipFile(ARCHIVE) as archive:
            archive.extractall(scratch)
        build = os.path.join(scratch, "Projet", "codex", "build.bat")
        result = subprocess.run(["cmd", "/c", build], cwd=os.path.dirname(build))
        exe = os.path.join(scratch, "Projet", "codex", "bin", "codex.exe")
        print("clean build:", "ok" if os.path.exists(exe) else "FAILED",
              "exit", result.returncode)
        return 0 if os.path.exists(exe) else 1
    finally:
        shutil.rmtree(scratch, ignore_errors=True)


if __name__ == "__main__":
    status = main()
    if status == 0 and "--verify" in sys.argv:
        status = clean_build()
    raise SystemExit(status)
