# Releasing a version

The installer is built on your PC, because the build needs QNX SDP 6.5 and `local/hmi-libs`. One command then puts it on
the releases page with the text of the version. Every version stays listed there. The commands are for `cmd.exe`.

## Once

```bash
winget install --id GitHub.cli
```

Close the window, open a new one, and sign in:

```bash
gh auth login
```

Get the code as a git clone (a ZIP download cannot be released from):

```bash
gh repo clone hu-craft1/NBTmonitor C:\NBTmonitor-git
```

```bash
xcopy C:\NBTmonitor\local C:\NBTmonitor-git\local /E /I
```

## Each version

For a new version, raise the number, write what changed, then commit and push both:

```bash
npm version 1.1.0 --no-git-tag-version
```

The text goes in `docs/releases/v1.1.0.md`.

To publish, in the clone:

```bash
cd C:\NBTmonitor-git
```

```bash
git pull
```

```bash
npm ci
```

```bash
python tools\release\release.py
```

The script stops without publishing if the folder differs from GitHub, if the text is missing or if the version
already has its installer. A release page published by hand, without the installer, gets it from the same command, as
long as the program has not changed since.

To publish the same version again, for example before anyone has downloaded it, add `--replace`. It removes the old
release page and its tag, after the new build has worked, and creates them again:

```bash
python tools\release\release.py --replace
```
