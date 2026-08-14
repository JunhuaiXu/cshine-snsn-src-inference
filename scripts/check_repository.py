#!/usr/bin/env python3
"""Perform lightweight source-tree and publication-boundary checks."""

from pathlib import Path
import re
import sys


ROOT = Path(__file__).resolve().parents[1]
REQUIRED = [
    "README.md",
    "REPRODUCE.md",
    ".gitignore",
    "requirements.txt",
    "LICENSE",
    "CITATION.cff",
    ".github/workflows/checks.yml",
    "data/README.md",
    "results/README.md",
    "docs/README.md",
    "docs/ANALYSIS_IO_MAP.md",
    "docs/PROVENANCE.md",
    "docs/REGISTERED_INPUTS.md",
    "docs/REPRODUCIBILITY_STATUS.md",
    "docs/TESTED_ENVIRONMENTS.md",
    "docs/THESIS_RESULT_MAP.md",
    "docs/FAST_COINCIDENCE_INPUT_CONTRACT.md",
    "config/README.md",
    "config/spectrum_set.example.tsv",
    "config/experiment_spectra.example.tsv",
    "config/impact_parameter_legacy.example.tsv",
    "config/symmetry_energy.example.tsv",
    "config/initial_momentum_model.example.tsv",
    "analysis/ibuu_postprocessing/SpectrumIO.hh",
    "analysis/ibuu_postprocessing/PlotHmtSpectra.C",
    "analysis/ibuu_postprocessing/PlotSpectrumSet.C",
    "analysis/ibuu_postprocessing/PlotMomentumDistributions.C",
    "analysis/ibuu_postprocessing/README.md",
    "analysis/response_folding/ResponseFolding.hh",
    "analysis/response_folding/InspectResponseMatrix.C",
    "analysis/response_folding/FoldHmtSpectra.C",
    "analysis/response_folding/CompareHistoricalFoldedSpectra.C",
    "analysis/response_folding/README.md",
    "analysis/hmt_inference/ShapeLikelihood.hh",
    "analysis/hmt_inference/DisplayTables.hh",
    "analysis/hmt_inference/FastBackgroundInference.hh",
    "analysis/hmt_inference/RunShapeLikelihood.C",
    "analysis/hmt_inference/GenerateDisplayTables.C",
    "analysis/hmt_inference/RunFastBackgroundInference.C",
    "analysis/hmt_inference/CompareHistoricalLikelihood.C",
    "analysis/hmt_inference/fit_hmt_likelihood.py",
    "analysis/hmt_inference/README.md",
    "scripts/run_hmt_likelihood.py",
    "scripts/run_display_tables.py",
    "scripts/validate_fast_background_handoff.py",
    "scripts/run_fast_background_inference.py",
    "scripts/compare_fast_background_products.py",
    "scripts/run_checks.py",
    "tests/TestResponseFolding.C",
    "tests/TestShapeLikelihood.cpp",
    "tests/TestDisplayTables.cpp",
    "tests/TestFastBackgroundInference.cpp",
    "tests/TestShapeLikelihoodRootIO.C",
    "tests/test_hmt_likelihood_fit.py",
    "tests/test_fast_background_cross_check.py",
    "tests/test_fast_background_handoff.py",
    "plotting/plot_ibuu_model_dependence.py",
    "plotting/plot_filtered_theory_experiment.py",
    "plotting/plot_hmt_likelihood.py",
    "plotting/plot_fast_background_cross_check.py",
    "plotting/README.md",
]
FORBIDDEN_SUFFIXES = {".root", ".pdf", ".png", ".jpg", ".jpeg", ".csv"}
SENSITIVE_PATTERNS = [
    re.compile(r"/nas/data/"),
    re.compile(r"/Users/"),
    re.compile(r"xjh\d+@"),
    re.compile(r"enpg\.cn"),
]
REQUIRED_GITIGNORE_LINES = {
    "data/*",
    "!data/README.md",
    "results/*",
    "!results/README.md",
    "config/*.tsv",
    "!config/*.example.tsv",
    "*.root",
    "*.pdf",
    "*.png",
    ".DS_Store",
}
DOCUMENTED_SOURCE_DIRECTORIES = ("analysis", "plotting", "scripts", "tests")
DOCUMENTED_SOURCE_SUFFIXES = {".py", ".C", ".cpp", ".hh"}


def main():
    errors = []
    for relative in REQUIRED:
        if not (ROOT / relative).is_file():
            errors.append("missing required file: {}".format(relative))

    gitignore_path = ROOT / ".gitignore"
    if gitignore_path.is_file():
        gitignore_lines = {
            line.strip()
            for line in gitignore_path.read_text(encoding="utf-8").splitlines()
            if line.strip() and not line.lstrip().startswith("#")
        }
        for required_line in sorted(REQUIRED_GITIGNORE_LINES - gitignore_lines):
            errors.append(
                "missing .gitignore publication rule: {}".format(required_line)
            )

    markdown_text = "\n".join(
        path.read_text(encoding="utf-8")
        for path in ROOT.rglob("*.md")
        if path.is_file() and ".git" not in path.parts
    )
    source_names = {}
    for directory in DOCUMENTED_SOURCE_DIRECTORIES:
        for path in (ROOT / directory).rglob("*"):
            if path.is_file() and path.suffix in DOCUMENTED_SOURCE_SUFFIXES:
                source_names.setdefault(path.name, []).append(path.relative_to(ROOT))
    for name, paths in sorted(source_names.items()):
        if len(paths) > 1:
            errors.append(
                "source basenames must be unique for documentation mapping: {} ({})".format(
                    name, ", ".join(str(path) for path in paths)
                )
            )
        if name not in markdown_text:
            errors.append(
                "source file is missing from the documentation: {}".format(paths[0])
            )

    for path in ROOT.rglob("*"):
        if ".git" in path.parts:
            continue
        relative = path.relative_to(ROOT)
        if path.is_symlink():
            errors.append(
                "symbolic link is not allowed in the public source tree: {}".format(
                    relative
                )
            )
            continue
        if not path.is_file():
            continue
        if path.name == ".DS_Store" or path.name.startswith("._"):
            errors.append("macOS metadata file: {}".format(relative))
            continue
        if relative.parts[0] in {"data", "results"} and relative.name != "README.md":
            # These directories are ignored runtime areas. Their registered
            # metadata may legitimately contain resolved private paths.
            continue
        if relative == Path("scripts/check_repository.py"):
            continue
        if path.suffix.lower() in FORBIDDEN_SUFFIXES:
            errors.append("forbidden generated/data file: {}".format(relative))
        if path.suffix.lower() not in {
            ".md",
            ".cff",
            ".yml",
            ".py",
            ".c",
            ".cc",
            ".cpp",
            ".h",
            ".hh",
            ".tsv",
            ".txt",
            "",
        }:
            continue
        try:
            text = path.read_text(encoding="utf-8")
        except UnicodeDecodeError:
            continue
        for pattern in SENSITIVE_PATTERNS:
            if pattern.search(text):
                errors.append(
                    "internal server information in {}: {}".format(
                        relative, pattern.pattern
                    )
                )

    if errors:
        for error in errors:
            print("ERROR: {}".format(error))
        return 1

    print("Repository checks passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
