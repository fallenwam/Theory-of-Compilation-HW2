#!/usr/bin/env python3
"""
selfcheck (homework 2) - the Windows counterpart of the course's `selfcheck` script.

Runs locally with g++ and Flex. On Windows it uses the environment installed by
setup_env.py.

    selfcheck <your submission zip file>        (selfcheck.cmd calls this file)

Checks the ZIP name and contents, builds in a temporary directory, and compares
stdout for two basic tests. The second test checks a syntax error.

The build commands are those of the course Makefile:
    flex scanner.lex
    g++ -std=c++20 -IEarley/include -o hw2 *.c *.cpp Earley/src/*.cpp
(keep this file in sync if the course Makefile changes).

Put the supplied Earley folder next to this script, as the checker provides it
for every build.

Exit code: 0 = "Ok to submit", 1 = a submission problem, 2 = missing tools.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path, PurePosixPath

IS_WIN = os.name == "nt"
DEFAULT_ENV = r"C:\compilers-env"
HERE = Path(__file__).resolve().parent

# Windows opens stdin/stdout in "text mode" (\n -> \r\n on output, Ctrl-Z ends the
# input); Linux does not.  This header switches the program to binary mode so it
# behaves like it does on the server.
BINMODE_H = """\
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
namespace { struct BinaryStdio { BinaryStdio() {
    _setmode(0, _O_BINARY); _setmode(1, _O_BINARY); _setmode(2, _O_BINARY); } } binaryStdio; }
#endif
"""

# the two basic tests: (input, expected stdout)
BASIC_TESTS = [
    (b"int f(int a) {\n    int x = 1 + 2 * a;\n    return x;\n}\n",
     b'\xe2\x94\x94\xe2\x94\x80\xe2\x94\x80Funcs\n    \xe2\x94\x94\xe2\x94\x80\xe2\x94\x80FuncDecl\n'
     b'        \xe2\x94\x9c\xe2\x94\x80\xe2\x94\x80ID: f\n'
     b'        \xe2\x94\x9c\xe2\x94\x80\xe2\x94\x80PrimitiveType: int\n'
     b'        \xe2\x94\x9c\xe2\x94\x80\xe2\x94\x80Formals\n'
     b'        \xe2\x94\x82   \xe2\x94\x94\xe2\x94\x80\xe2\x94\x80Formal\n'
     b'        \xe2\x94\x82       \xe2\x94\x9c\xe2\x94\x80\xe2\x94\x80ID: a\n'
     b'        \xe2\x94\x82       \xe2\x94\x94\xe2\x94\x80\xe2\x94\x80PrimitiveType: int\n'
     b'        \xe2\x94\x94\xe2\x94\x80\xe2\x94\x80Statements\n'
     b'            \xe2\x94\x9c\xe2\x94\x80\xe2\x94\x80VarDecl\n'
     b'            \xe2\x94\x82   \xe2\x94\x9c\xe2\x94\x80\xe2\x94\x80ID: x\n'
     b'            \xe2\x94\x82   \xe2\x94\x9c\xe2\x94\x80\xe2\x94\x80PrimitiveType: int\n'
     b'            \xe2\x94\x82   \xe2\x94\x94\xe2\x94\x80\xe2\x94\x80BinOp: +\n'
     b'            \xe2\x94\x82       \xe2\x94\x9c\xe2\x94\x80\xe2\x94\x80Num: 1\n'
     b'            \xe2\x94\x82       \xe2\x94\x94\xe2\x94\x80\xe2\x94\x80BinOp: *\n'
     b'            \xe2\x94\x82           \xe2\x94\x9c\xe2\x94\x80\xe2\x94\x80Num: 2\n'
     b'            \xe2\x94\x82           \xe2\x94\x94\xe2\x94\x80\xe2\x94\x80ID: a\n'
     b'            \xe2\x94\x94\xe2\x94\x80\xe2\x94\x80Return\n'
     b'                \xe2\x94\x94\xe2\x94\x80\xe2\x94\x80ID: x\n'),
    (b"void main() {\n    int x = ;\n}\n",
     b"line 2: syntax error\n"),
]


def say(msg):
    print(msg, flush=True)


def find_tools():
    """(env, work folder) with g++ and flex on the PATH, or exit with a message."""
    env = os.environ.copy()
    if IS_WIN:
        root = Path(os.environ.get("COMPILERS_ENV") or DEFAULT_ENV)
        if (root / "w64devkit" / "bin" / "g++.exe").is_file() and (root / "flex" / "flex.exe").is_file():
            env["PATH"] = os.pathsep.join(
                [str(root / "w64devkit" / "bin"), str(root / "flex"), env.get("PATH", "")])
            return env, root / "work"
        say("Build environment not found in %s.  Run  python setup_env.py  first." % root)
        sys.exit(2)
    missing = [t for t in ("g++", "flex") if not shutil.which(t)]
    if missing:
        say("Missing tools: %s.  Install them (e.g. sudo apt install g++ flex)." % ", ".join(missing))
        sys.exit(2)
    return env, None


def run(cmd, cwd, env):
    exe = shutil.which(cmd[0], path=env.get("PATH")) or cmd[0]
    return subprocess.run([exe] + cmd[1:], cwd=str(cwd), env=env,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT)


def submission_error(archive):
    files = set()
    for member in archive.infolist():
        path = PurePosixPath(member.filename.replace("\\", "/"))
        parts = [part.casefold() for part in path.parts]
        name = path.name.casefold()
        if ("earley" in parts or name in {"makefile", "hw2", "hw2.exe", "hw2.out"}
                or name.startswith("lex.yy.")):
            return f"Do not include {member.filename} in the submission ZIP."
        if not member.is_dir():
            files.add(PurePosixPath(member.filename))

    for needed in ("scanner.lex", "parser.cpp"):
        if PurePosixPath(needed) not in files:
            return f"Put {needed} at the root of the submission ZIP."
    return None


def main():
    try:
        sys.stdout.reconfigure(errors="replace")
    except Exception:  # noqa: BLE001
        pass

    if len(sys.argv) < 2 or not sys.argv[1]:
        say("Usage: selfcheck <your submission zip file>")
        return 1
    zip_path = Path(sys.argv[1])
    if not zip_path.is_file():
        say("Submission zip file not found!")
        return 1
    if not re.fullmatch(r"[0-9]+-[0-9]+\.zip", zip_path.name):
        say("Name your submission ID1-ID2.zip using the two student IDs.")
        return 1

    env, work_root = find_tools()
    if work_root is not None:
        work_root.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="hw2-selfcheck-", dir=work_root) as directory:
        tmp = Path(directory)
        try:
            with zipfile.ZipFile(zip_path) as archive:
                error = submission_error(archive)
                if error is not None:
                    say(error)
                    return 1
                archive.extractall(tmp)
        except Exception:  # noqa: BLE001
            say("Unable to unzip submission file!")
            return 1

        lib = HERE / "Earley"
        if not (lib / "include").is_dir() or not (lib / "src").is_dir():
            say("Put the supplied Earley folder next to selfcheck.py.")
            return 1
        shutil.copytree(lib, tmp / "Earley")

        if run(["flex", "scanner.lex"], tmp, env).returncode != 0:
            say("Cannot build submission! flex")
            return 1

        say("Building (this can take up to a minute) ...")
        sources = sorted(p.name for p in tmp.iterdir() if p.suffix in (".c", ".cpp"))
        sources += ["Earley/src/" + p.name for p in sorted((tmp / "Earley" / "src").glob("*.cpp"))]
        gpp = ["g++", "-std=c++20"]
        if IS_WIN:
            (tmp / "binmode.h").write_bytes(BINMODE_H.encode("ascii"))
            gpp += ["-include", "binmode.h"]
        exe = tmp / ("hw2.exe" if IS_WIN else "hw2")
        gpp += ["-IEarley/include", "-o", exe.name]
        if run(gpp + sources, tmp, env).returncode != 0:
            say("Cannot build submission! g++")
            return 1
        if not exe.is_file():
            say("Cannot build submission! last")
            return 1

        for i, (inp, want) in enumerate(BASIC_TESTS, start=1):
            try:
                # The handout compares stdout with the expected output.
                result = subprocess.run([str(exe)], input=inp, stdout=subprocess.PIPE,
                                        stderr=subprocess.DEVNULL, timeout=30, cwd=str(tmp), env=env)
                got = result.stdout
            except subprocess.TimeoutExpired:
                got = b""
            if got != want:
                say("Failed test #%d!" % i)
                return 1

        say("Ok to submit :)")
        return 0


if __name__ == "__main__":
    sys.exit(main())
