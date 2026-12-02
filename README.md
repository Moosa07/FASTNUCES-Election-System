# FAST-NUCES Election System

A standalone Windows desktop election **demonstration** written in C with a native Win32 graphical interface. It models voter registration, administrator-managed candidates, one-vote-per-account rules, election opening/closing, results, local persistence, and an append-only audit log.

> **Educational use only.** This project is not an online or production election service and must not be used to conduct binding elections or collect real voter information. It runs on one computer, uses local files, and does not provide independent voter identity verification, a secure voting protocol, or tamper-proof storage.

---

## Contents

- [Features](#features)
- [Project structure](#project-structure)
- [Requirements](#requirements)
- [Build and run](#build-and-run)
- [Demo accounts](#demo-accounts)
- [Tests](#tests)
- [Local data](#local-data)
- [Releases](#releases)
- [Limitations](#limitations)

## Features

- Native Windows GUI built with the Win32 API.
- Voter self-registration and username/password login.
- Administrator account for candidate management and election controls.
- Election open/close state persisted locally.
- One recorded vote per voter account while an election is open.
- Administrator results view with candidate vote totals.
- Local persistence for accounts, candidates, votes, and election state.
- SHA-256 password digests and a hash-linked audit log for classroom demonstrations.
- Regression tests for role restrictions, election state, vote limits, resets, and persistence.
- GitHub Actions workflow builds and tests the Windows executable and publishes it for version tags.

## Project structure

| Path | Purpose |
| --- | --- |
| `include/app.h` | Shared types, limits, and application API |
| `src/main.c` | Windows application entry point |
| `src/gui.c` | Native Win32 login, voter, and administrator screens |
| `src/app.c` | Login, registration, and vote rules |
| `src/election.c` | Election open/close and reset operations |
| `src/storage.c` | Local data files and audit log |
| `src/sha256.c` | SHA-256 helper |
| `tests/test_election.c` | Election and persistence regression tests |
| `.github/workflows/` | Windows CI and release automation |

## Requirements

- Windows 10 or later
- GCC for Windows (MinGW-w64/UCRT64)
- GNU Make

The easiest setup is [MSYS2](https://www.msys2.org/). In the UCRT64 terminal, install the compiler and Make:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc make
```

## Build and run

Clone the repository and build from its root using the MSYS2 UCRT64 terminal:

```bash
git clone https://github.com/moosa07/fastnuces-election-system.git
cd fastnuces-election-system
make
./build/election.exe
```

Or build and launch directly with GCC:

```bash
mkdir -p build
gcc -std=c11 -O2 -DUNICODE -D_UNICODE -Iinclude -Wall -Wextra -pedantic \
  -static -mwindows src/main.c src/app.c src/storage.c src/election.c src/gui.c src/sha256.c \
  -o build/election.exe -lcomctl32
./build/election.exe
```

## Demo accounts

The first launch creates these accounts if no user data exists:

| Role | Username | Password |
| --- | --- | --- |
| Administrator | `admin` | `admin123` |
| Voter | `voter` | `voter123` |

Change these credentials before sharing a local demo. The administrator can add candidates, open or close voting, inspect totals, and reset the demo election. Voters can register, select a candidate while the election is open, and submit one vote for their account.

## Tests

Run the regression suite with:

```bash
make test
```

Test data is isolated under `build/test-work/data` and removed when the test run finishes.

## Local data

The application creates a `data` directory relative to its current working directory. It contains:

- `users.dat`, `candidates.dat`, `votes.dat`, and `election.dat` — application state
- `audit.log` — hash-linked audit entries for registration, election changes, and voting

These are local demonstration files, not a database or a secure election record. Back up or remove the directory only when the application is closed. Data files are not portable across incompatible program versions.

## Releases

The [Releases page](https://github.com/moosa07/fastnuces-election-system/releases) will contain the Windows executable for tagged versions. The GitHub Actions workflow builds and runs tests before publishing a release for tags named `vMAJOR.MINOR.PATCH` (for example, `v1.0.0`).

## Limitations

This is a single-computer prototype, not a networked application: separate computers do not share voter accounts or election state. Account registration is not tied to university identity, and local administrators can edit or replace the data files. Passwords are hashed with plain SHA-256 without a password-specific salt or work factor. The audit log is not independently verified or protected from a machine owner. These design choices make the application suitable only for coursework and local demonstrations, not real elections.

---

FAST-NUCES coursework project.
