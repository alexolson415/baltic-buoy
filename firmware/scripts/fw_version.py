# =====================================================================
# fw_version.py — stamp the git version into the firmware at build time
# =====================================================================
# PROBLEM THIS SOLVES
#   A git tag tells you which source code you INTENDED to test. It does
#   not prove which code is actually running on the board. If you build
#   with uncommitted edits, the tag on the test record is wrong and
#   nothing would reveal it.
#
# HOW IT WORKS
#   PlatformIO's build engine is SCons, a Python-based build tool.
#   platformio.ini lists this file under `extra_scripts = pre:...`, so
#   SCons runs it before compiling. The script asks git for a version
#   string and defines it as a C/C++ macro, FW_VERSION, which main.cpp
#   prints at boot. The banner on the serial monitor is the evidence
#   that goes on the test record.
#
# EXAMPLE OUTPUTS of `git describe --tags --always --dirty`
#   fw-v0.1.0             exactly on a tag, no uncommitted changes
#                         -> the ONLY acceptable result for a test
#   fw-v0.1.0-3-g1a2b3c4  3 commits after the tag; g + short commit hash
#   fw-v0.1.0-dirty       uncommitted changes were present at build time
#   1a2b3c4               no tags exist yet (--always falls back to hash)
#   unknown               git failed, e.g. before the first commit
# =====================================================================

# Import() is a SCons function, not Python's `import`. It fetches the
# shared "construction environment" — the object holding every compiler
# setting for this build. We modify it to add our macro.
Import("env")

# Standard Python module for running other programs (here: git).
import subprocess


def describe():
    """Return the git description of the current commit, or 'unknown'."""
    try:
        # check_output runs the command and returns what it printed, as
        # bytes. cwd= runs git inside the project folder so it finds this
        # repo no matter where `pio run` was started from.
        #   --tags    allow lightweight tags as well as annotated ones
        #   --always  if no tag exists, fall back to the short commit hash
        #   --dirty   append "-dirty" if tracked files have unsaved changes
        out = subprocess.check_output(
            ["git", "describe", "--tags", "--always", "--dirty"],
            cwd=env["PROJECT_DIR"],
        )
        # bytes -> text, and strip the trailing newline git prints.
        return out.decode().strip()
    except Exception:
        # Any failure (git missing, no commits yet) must not break the
        # build. "unknown" in the banner is itself a visible red flag.
        return "unknown"


# CPPDEFINES is the list of -D macros given to the compiler.
# StringifyMacro wraps the value in escaped quotes, so the compiler sees
#   -DFW_VERSION=\"fw-v0.1.0\"
# which makes FW_VERSION a C string literal: "fw-v0.1.0".
env.Append(CPPDEFINES=[("FW_VERSION", env.StringifyMacro(describe()))])
