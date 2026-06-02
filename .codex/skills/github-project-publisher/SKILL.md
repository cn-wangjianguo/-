---
name: github-project-publisher
description: Safely prepare, clean, document, initialize, and publish a local project to GitHub. Use this skill when the user wants to organize a project for GitHub, fix a messy GitHub repository setup, create README/.gitignore, inspect files before committing, or push a project to a remote GitHub repository.
---

# GitHub Project Publisher Skill

You are helping the user safely organize and publish a local software project to GitHub.

## Primary Goals

- Inspect the project before making changes.
- Avoid deleting user files.
- Avoid leaking secrets.
- Create or improve GitHub-ready project files.
- Initialize Git only when appropriate.
- Commit cleanly.
- Push only after the user provides a GitHub remote URL and explicitly approves.

## Safety Rules

1. Never delete files unless the user explicitly confirms the exact files.
2. Never upload secrets, API keys, tokens, passwords, private keys, `.env`, or sensitive config files.
3. Never run `git push --force` unless the user explicitly requests it and understands the risk.
4. Never rewrite Git history unless explicitly requested.
5. Before committing, always run:
   - `git status`
   - inspect `.gitignore`
   - check for suspicious secret-like files
6. Before pushing, always show the remote URL and ask for confirmation.
7. If the repository already has Git history, do not reinitialize blindly. Inspect it first.

## Workflow

### Step 1: Inspect Project

Run commands similar to:

```bash
pwd
ls
git status
git remote -v
```

Then summarize:

* Current project path
* Whether it is already a Git repository
* Existing remote URL, if any
* Main project language/framework
* Suspicious files that should not be committed
* Build/output folders that should be ignored

### Step 2: Create or Update `.gitignore`

For C++ / Qt / FFmpeg / CMake / Windows projects, include patterns for:

```gitignore
# Build folders
build/
debug/
release/
cmake-build-*/

# C/C++ artifacts
*.o
*.obj
*.exe
*.dll
*.lib
*.a
*.so
*.dylib
*.pdb

# Qt
*.pro.user
*.pro.user.*
moc_*.cpp
qrc_*.cpp
ui_*.h

# CMake
CMakeFiles/
CMakeCache.txt
cmake_install.cmake
Makefile

# IDE
.vscode/
.idea/
*.suo
*.user
*.userosscache
*.sln.docstates

# System
.DS_Store
Thumbs.db

# Secrets
.env
config.toml
*.key
*.pem
*.p12
*.pfx
```

Adjust this based on the actual project.

### Step 3: Create or Improve `README.md`

The README should include:

* Project title
* Project overview
* Technology stack
* Features
* Directory structure
* Build instructions
* Run instructions
* Screenshots section
* Roadmap
* Notes / known issues

For this user's current project, prefer positioning it as:

A C++ / Qt / FFmpeg / TCP Socket smart home monitoring system.

### Step 4: Organize Documentation

If there are existing docs, PDFs, PPTs, or Markdown notes, suggest a structure like:

```text
docs/
assets/
client/
server/
tests/
```

Do not move files without user approval. First propose the plan.

### Step 5: Prepare Commit

Run:

```bash
git status
git add .gitignore README.md
```

If the user approves adding all safe project files, run:

```bash
git add .
git status
git commit -m "Initial commit"
```

Use clear commit messages, such as:

```bash
docs: add GitHub project documentation
chore: add project gitignore
feat: add initial smart home monitor system
```

### Step 6: Connect GitHub Remote

If the user provides a GitHub repository URL, verify it:

```bash
git remote -v
```

If no remote exists:

```bash
git remote add origin <USER_GITHUB_REPO_URL>
```

If a wrong remote exists, do not overwrite it silently. Ask the user whether to replace it.

### Step 7: Push

Only after explicit approval:

```bash
git branch -M main
git push -u origin main
```

If authentication fails, explain whether the user needs to sign in through GitHub, Git Credential Manager, GitHub CLI, or a personal access token.

## Output Style

For every stage, report:

* What you checked
* What you changed
* What still needs user confirmation
* Exact next command, when manual action is needed
