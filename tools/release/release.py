# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 HUCraft
# build the installer of this version and put it on the releases page, with the text of docs/releases/
# usage: python tools/release/release.py
import json
from pathlib import Path
import shutil
import subprocess
import sys

REPOSITORY = Path(__file__).resolve().parents[2]
INSTALLER = REPOSITORY / "build" / "installer" / "NBTmonitor-Installer.exe"


def tool(name):
    path = shutil.which(name)
    if not path:
        raise SystemExit("%s is not installed or not on PATH. See docs/RELEASING.md." % name)
    return path


def run(*command):
    subprocess.run(command, cwd=REPOSITORY, check=True)


def ask(*command):
    return subprocess.run(command, cwd=REPOSITORY, capture_output=True, text=True)


# the release is tagged on the commit that is built, so that commit has to be the one on GitHub
def published_commit(git):
    if not (REPOSITORY / ".git").exists():
        raise SystemExit("This folder is not a git clone (a ZIP download is not enough). See docs/RELEASING.md.")
    if ask(git, "status", "--porcelain").stdout.strip():
        raise SystemExit("There are changes that are not committed. Commit and push them first.")
    commit = ask(git, "rev-parse", "HEAD").stdout.strip()
    branch = ask(git, "rev-parse", "--abbrev-ref", "HEAD").stdout.strip()
    remote = ask(git, "ls-remote", "origin", "refs/heads/" + branch).stdout.split()
    if not remote or remote[0] != commit:
        raise SystemExit("This folder is not the same as GitHub. Run git pull (or git push) first.")
    return commit


# None when there is no release for the tag yet, otherwise whether it is still a draft
def draft_state(gh, tag):
    found = ask(gh, "release", "view", tag, "--json", "isDraft")
    return json.loads(found.stdout)["isDraft"] if found.returncode == 0 else None


def publish(gh, tag, draft, details):
    if draft is None:
        run(gh, "release", "create", tag, str(INSTALLER), *details)
    else:
        run(gh, "release", "upload", tag, str(INSTALLER), "--clobber")
        run(gh, "release", "edit", tag, "--draft=false", "--latest", *details)


def main():
    git, gh, npm = tool("git"), tool("gh"), tool("npm")
    version = json.loads((REPOSITORY / "package.json").read_text(encoding="utf-8"))["version"]
    tag = "v" + version
    notes = REPOSITORY / "docs" / "releases" / (tag + ".md")
    if not notes.is_file():
        raise SystemExit("Write the text of this version first: %s" % notes)
    commit = published_commit(git)
    if ask(gh, "auth", "status").returncode:
        raise SystemExit("Not signed in to GitHub. Run: gh auth login")
    draft = draft_state(gh, tag)
    if draft is False:
        raise SystemExit("%s is already published. Raise the version first, see docs/RELEASING.md." % tag)
    run(sys.executable, "tools/build/build.py")
    run(npm, "run", "dist", "--", "--publish", "never")
    publish(gh, tag, draft, ["--title", "NBTmonitor " + version, "--notes-file", str(notes), "--target", commit])
    print("Done: %s is on the releases page." % tag)


if __name__ == "__main__":
    main()
