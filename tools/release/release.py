# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 HUCraft
# build the installer of this version and put it on the releases page, with the text of docs/releases/
# usage: python tools/release/release.py [--replace]  (--replace: publish the same version again)
import json
from pathlib import Path
import shutil
import subprocess
import sys

REPOSITORY = Path(__file__).resolve().parents[2]
INSTALLER = REPOSITORY / "build" / "installer" / "NBTmonitor-Installer.exe"
# what the installer is built from
PROGRAM = ("apps", "platform", "third_party", "installer", "tools/build", "package.json", "package-lock.json")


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


# None when there is no release for the tag yet
def found_release(gh, tag):
    found = ask(gh, "release", "view", tag, "--json", "isDraft,isPrerelease,assets")
    return json.loads(found.stdout) if found.returncode == 0 else None


# a page published by hand has no installer yet: it only gets one built from the code its tag names
def check_published(git, tag, release):
    if any(asset["name"] == INSTALLER.name for asset in release["assets"]):
        raise SystemExit("%s already has its installer. Raise the version first, see docs/RELEASING.md." % tag)
    run(git, "fetch", "origin", "+refs/tags/%s:refs/tags/%s" % (tag, tag))
    if ask(git, "diff", "--quiet", tag, "HEAD", "--", *PROGRAM).returncode:
        raise SystemExit("The program changed since %s. Raise the version first, see docs/RELEASING.md." % tag)


def publish(gh, tag, release, details):
    if release is None:
        run(gh, "release", "create", tag, str(INSTALLER), *details)
        return
    run(gh, "release", "upload", tag, str(INSTALLER), "--clobber")
    if release["isDraft"]:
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
    release = found_release(gh, tag)
    published = bool(release) and not release["isDraft"]
    replace = published and "--replace" in sys.argv[1:]
    if published and not replace:
        check_published(git, tag, release)
    run(sys.executable, "tools/build/build.py")
    run(npm, "run", "dist", "--", "--publish", "never")
    details = ["--title", "NBTmonitor " + version, "--notes-file", str(notes), "--target", commit]
    if replace:  # the old page and its tag go only now, after a build that worked
        run(gh, "release", "delete", tag, "--cleanup-tag", "--yes")
        details += ["--prerelease"] if release["isPrerelease"] else []
        release = None
    publish(gh, tag, release, details)
    print("Done: %s is on the releases page." % tag)


if __name__ == "__main__":
    main()
