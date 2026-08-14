#!/usr/bin/env python3
"""Generate the frozen four-MeV theory--experiment display tables."""

import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
MACRO = ROOT / "analysis" / "hmt_inference" / "GenerateDisplayTables.C"
DOPPLER_FACTOR = 1.04631
DISPLAY_REBIN_FACTOR = 4
THEORY_SCALE_PER_MEV = 2.5e9


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def cpp_string(value):
    return str(value).replace("\\", "\\\\").replace('"', '\\"')


def root_version():
    executable = shutil.which("root-config")
    if not executable:
        return None
    result = subprocess.run(
        [executable, "--version"],
        universal_newlines=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        check=False,
    )
    return result.stdout.strip() if result.returncode == 0 else None


def table_shape(path):
    rows = []
    for line in path.read_text(encoding="utf-8").splitlines():
        if line.strip():
            rows.append(line.split())
    if not rows:
        raise ValueError("Generated table is empty: {}".format(path))
    columns = len(rows[0])
    if any(len(row) != columns for row in rows):
        raise ValueError("Generated table has inconsistent columns: {}".format(path))
    for row in rows:
        for value in row:
            parsed = float(value)
            if not (float("-inf") < parsed < float("inf")):
                raise ValueError("Generated table contains a non-finite value")
    return len(rows), columns


def parse_args():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--likelihood-summary", required=True, type=Path)
    parser.add_argument("--theory", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--root-executable", default="root")
    parser.add_argument("--theory-sha256", default="")
    parser.add_argument(
        "--historical-statistical-errors",
        action="store_true",
        help=(
            "retain the publication table's untransformed statistical-error "
            "column; the default applies the same 1/1.04631 Jacobian as counts"
        ),
    )
    parser.add_argument("--theory-scale-per-mev", type=float, default=THEORY_SCALE_PER_MEV)
    parser.add_argument("--overwrite", action="store_true")
    return parser.parse_args()


def main():
    args = parse_args()
    summary = args.likelihood_summary.resolve()
    theory = args.theory.resolve()
    output = args.output.resolve()
    if not summary.is_file():
        raise FileNotFoundError("Missing likelihood summary: {}".format(summary))
    if not theory.is_file():
        raise FileNotFoundError("Missing theory ROOT file: {}".format(theory))
    if args.theory_scale_per_mev <= 0.0:
        raise ValueError("--theory-scale-per-mev must be positive")
    if output.exists():
        if not output.is_dir():
            raise NotADirectoryError("Output path is not a directory: {}".format(output))
        if any(output.iterdir()) and not args.overwrite:
            raise FileExistsError(
                "Output directory is not empty; pass --overwrite: {}".format(output)
            )

    theory_digest = sha256(theory)
    if args.theory_sha256 and theory_digest != args.theory_sha256.lower():
        raise ValueError("Theory ROOT SHA-256 does not match --theory-sha256")
    output.mkdir(parents=True, exist_ok=True)
    metadata_path = output / "display_table_metadata.json"
    metadata = {
        "schema_version": 1,
        "created_utc": datetime.now(timezone.utc).isoformat(),
        "status": "running",
        "inputs": {
            "likelihood_summary": {
                "path": str(summary),
                "sha256": sha256(summary),
                "size_bytes": summary.stat().st_size,
                "tree": "spectrum_likelihood",
            },
            "theory": {
                "path": str(theory),
                "sha256": theory_digest,
                "size_bytes": theory.stat().st_size,
                "tree": "tree",
                "branches": ["energies_cm", "counts_cm", "HMT_rate"],
            },
        },
        "configuration": {
            "histogram": "histDiff",
            "input_bins": 200,
            "input_axis_mev": [0.0, 200.0],
            "retained_lab_range_mev": [0.0, 100.0],
            "display_rebin_factor": DISPLAY_REBIN_FACTOR,
            "doppler_factor": DOPPLER_FACTOR,
            "transform_statistical_error": not args.historical_statistical_errors,
            "statistical_error_divisor": (
                DOPPLER_FACTOR if not args.historical_statistical_errors else 1.0
            ),
            "systematic_variations": 8,
            "sample_standard_deviation_denominator": 7,
            "theory_hmt_percent": [0, 10, 20, 30, 40],
            "theory_first_point_index": 1,
            "theory_number_of_points": 99,
            "theory_scale_per_mev": args.theory_scale_per_mev,
            "theory_display_scale": args.theory_scale_per_mev
            * DISPLAY_REBIN_FACTOR,
        },
        "root_version": root_version(),
    }
    metadata_path.write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")

    root_executable = shutil.which(args.root_executable)
    if not root_executable:
        raise FileNotFoundError("Cannot find ROOT executable: {}".format(args.root_executable))
    expression = '{}("{}","{}","{}",{},{:.17g},{})'.format(
        cpp_string(MACRO),
        cpp_string(summary),
        cpp_string(theory),
        cpp_string(output),
        "false" if args.historical_statistical_errors else "true",
        args.theory_scale_per_mev,
        "true" if args.overwrite else "false",
    )
    command = [root_executable, "-l", "-b", "-q", expression]
    metadata["command"] = command
    metadata_path.write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    completed = subprocess.run(command, cwd=str(ROOT), check=False)
    metadata["returncode"] = completed.returncode
    if completed.returncode != 0:
        metadata["status"] = "failed"
        metadata_path.write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
        return completed.returncode

    experiment = output / "ExpDATA.txt"
    folded_theory = output / "BUUDATA.txt"
    missing = [str(path) for path in (experiment, folded_theory) if not path.is_file()]
    if missing:
        metadata["status"] = "failed-output-check"
        metadata["missing_outputs"] = missing
        metadata_path.write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
        raise RuntimeError("ROOT returned success but outputs are missing: {}".format(missing))

    experiment_shape = table_shape(experiment)
    theory_shape = table_shape(folded_theory)
    if experiment_shape != (25, 4):
        raise RuntimeError("ExpDATA.txt must have 25 rows and four columns")
    if theory_shape != (99, 6):
        raise RuntimeError("BUUDATA.txt must have 99 rows and six columns")
    metadata["outputs"] = {
        "experiment": {
            "path": str(experiment),
            "sha256": sha256(experiment),
            "size_bytes": experiment.stat().st_size,
            "rows": experiment_shape[0],
            "columns": experiment_shape[1],
        },
        "theory": {
            "path": str(folded_theory),
            "sha256": sha256(folded_theory),
            "size_bytes": folded_theory.stat().st_size,
            "rows": theory_shape[0],
            "columns": theory_shape[1],
        },
    }
    metadata["status"] = "completed"
    metadata_path.write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    print("Completed display-table generation in {}".format(output))
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception as error:
        print("ERROR: {}".format(error), file=sys.stderr)
        sys.exit(1)
