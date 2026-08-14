#!/usr/bin/env python3
"""Run the repository's data-free validation suite from one entry point."""

import argparse
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import tempfile


ROOT = Path(__file__).resolve().parents[1]
PYTHON_TESTS = (
    "tests/test_hmt_likelihood_fit.py",
    "tests/test_fast_background_cross_check.py",
    "tests/test_fast_background_handoff.py",
)
CPP_TESTS = (
    ("tests/TestShapeLikelihood.cpp", "TestShapeLikelihood"),
    ("tests/TestDisplayTables.cpp", "TestDisplayTables"),
    ("tests/TestFastBackgroundInference.cpp", "TestFastBackgroundInference"),
)
ROOT_TESTS = (
    "tests/TestResponseFolding.C()",
    "tests/TestShapeLikelihoodRootIO.C()",
)
CLI_SCRIPTS = (
    "analysis/hmt_inference/fit_hmt_likelihood.py",
    "plotting/plot_fast_background_cross_check.py",
    "plotting/plot_filtered_theory_experiment.py",
    "plotting/plot_hmt_likelihood.py",
    "plotting/plot_ibuu_model_dependence.py",
    "scripts/compare_fast_background_products.py",
    "scripts/run_checks.py",
    "scripts/run_display_tables.py",
    "scripts/run_fast_background_inference.py",
    "scripts/run_hmt_likelihood.py",
    "scripts/validate_fast_background_handoff.py",
)


def parse_arguments():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--root",
        choices=("auto", "skip", "require"),
        default="auto",
        help=(
            "ROOT-test policy: auto runs the tests only when a probe succeeds; "
            "skip omits them; require fails unless both ROOT tests pass."
        ),
    )
    return parser.parse_args()


def display_command(command):
    return " ".join(shlex.quote(str(value)) for value in command)


def run(command, environment):
    command = [str(value) for value in command]
    print("+ {}".format(display_command(command)), flush=True)
    subprocess.run(command, cwd=str(ROOT), env=environment, check=True)


def check_help(script, environment):
    command = [sys.executable, script, "--help"]
    print("+ {}".format(display_command(command)), flush=True)
    result = subprocess.run(
        command,
        cwd=str(ROOT),
        env=environment,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        universal_newlines=True,
    )
    if result.returncode != 0:
        raise RuntimeError(
            "CLI help failed for {}:\n{}".format(script, result.stdout.rstrip())
        )


def python_sources():
    sources = []
    for path in ROOT.rglob("*.py"):
        relative = path.relative_to(ROOT)
        if relative.parts[0] in {"data", "results"}:
            continue
        sources.append(str(relative))
    return sorted(sources)


def find_compiler():
    requested = os.environ.get("CXX")
    if requested:
        resolved = shutil.which(requested)
        if resolved:
            return resolved
        raise RuntimeError("CXX executable was not found: {}".format(requested))
    for candidate in ("c++", "g++", "clang++"):
        resolved = shutil.which(candidate)
        if resolved:
            return resolved
    raise RuntimeError("No C++ compiler was found")


def root_is_working(root_executable, environment):
    command = [
        root_executable,
        "-l",
        "-b",
        "-q",
        "-e",
        "gSystem->Exit(0);",
    ]
    probe = subprocess.run(
        command,
        cwd=str(ROOT),
        env=environment,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        universal_newlines=True,
    )
    if probe.returncode == 0:
        return True, ""
    lines = [line.strip() for line in probe.stdout.splitlines() if line.strip()]
    detail = lines[-1] if lines else "ROOT probe returned status {}".format(
        probe.returncode
    )
    return False, detail


def main():
    arguments = parse_arguments()
    with tempfile.TemporaryDirectory(prefix="cshine-src-checks-") as temporary:
        temporary_path = Path(temporary)
        environment = os.environ.copy()
        environment["PYTHONDONTWRITEBYTECODE"] = "1"
        environment["PYTHONPYCACHEPREFIX"] = str(temporary_path / "pycache")
        environment["MPLCONFIGDIR"] = str(temporary_path / "matplotlib")
        environment["XDG_CACHE_HOME"] = str(temporary_path / "cache")

        print("== Repository boundary ==", flush=True)
        run([sys.executable, "scripts/check_repository.py"], environment)

        print("== Python syntax ==", flush=True)
        run([sys.executable, "-m", "py_compile"] + python_sources(), environment)

        print("== Command-line entry points ==", flush=True)
        for script in CLI_SCRIPTS:
            check_help(script, environment)

        print("== Python tests ==", flush=True)
        for test in PYTHON_TESTS:
            run([sys.executable, test], environment)

        print("== ROOT-independent C++ tests ==", flush=True)
        compiler = find_compiler()
        for source, name in CPP_TESTS:
            executable = temporary_path / name
            run(
                [
                    compiler,
                    "-std=c++14",
                    "-Wall",
                    "-Wextra",
                    "-Werror",
                    source,
                    "-o",
                    executable,
                ],
                environment,
            )
            run([executable], environment)

        root_status = "skipped by request"
        if arguments.root != "skip":
            root_executable = shutil.which("root")
            if root_executable is None:
                if arguments.root == "require":
                    raise RuntimeError("ROOT was required but no root executable was found")
                root_status = "skipped: root executable not found"
            else:
                working, detail = root_is_working(root_executable, environment)
                if not working:
                    if arguments.root == "require":
                        raise RuntimeError("ROOT probe failed: {}".format(detail))
                    root_status = "skipped: ROOT probe failed ({})".format(detail)
                else:
                    print("== Synthetic ROOT tests ==", flush=True)
                    for macro in ROOT_TESTS:
                        run([root_executable, "-l", "-b", "-q", macro], environment)
                    root_status = "passed"

        print("== Summary ==", flush=True)
        print("Repository, Python, and C++ checks passed.")
        print("ROOT tests: {}.".format(root_status))
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, RuntimeError, subprocess.CalledProcessError) as error:
        print("ERROR: {}".format(error), file=sys.stderr)
        sys.exit(1)
