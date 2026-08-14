#!/usr/bin/env python3
"""Compare direct fast-background products with registered historical outputs."""

import argparse
import hashlib
import json
from pathlib import Path
import sys

import numpy as np


DOPPLER_FACTOR = 1.04631
HMT_PERCENT = np.arange(0.0, 45.0, 5.0)


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def load_table(path, columns):
    path = Path(path).expanduser().resolve()
    if not path.is_file():
        raise FileNotFoundError("Missing comparison input: {}".format(path))
    values = np.loadtxt(str(path), ndmin=2)
    if values.shape[1] != columns or not np.all(np.isfinite(values)):
        raise ValueError(
            "{} must be a finite {}-column table".format(path, columns)
        )
    return values


def load_historical_likelihood_root(path):
    path = Path(path).expanduser().resolve()
    if not path.is_file():
        raise FileNotFoundError("Missing historical likelihood ROOT: {}".format(path))
    try:
        import ROOT
    except ImportError as error:
        raise RuntimeError("PyROOT is required for historical ROOT comparison") from error
    root_file = ROOT.TFile.Open(str(path), "READ")
    if not root_file or root_file.IsZombie():
        raise RuntimeError("Cannot open historical likelihood ROOT: {}".format(path))
    tree = root_file.Get("treeSysErr")
    if not tree or not tree.InheritsFrom("TTree") or tree.GetEntries() != 1:
        root_file.Close()
        raise RuntimeError("Expected one-entry TTree treeSysErr")
    if not tree.GetBranch("FLikeValue"):
        root_file.Close()
        raise RuntimeError("Missing treeSysErr:FLikeValue")
    tree.GetEntry(0)
    values = np.asarray([float(value) for value in tree.FLikeValue], dtype=float)
    root_file.Close()
    if values.shape != HMT_PERCENT.shape or not np.all(np.isfinite(values)):
        raise ValueError("Historical FLikeValue must contain nine finite values")
    return np.column_stack((HMT_PERCENT, values))


def difference_summary(current, reference):
    difference = np.abs(np.asarray(current) - np.asarray(reference))
    denominator = np.maximum(np.abs(reference), np.finfo(float).tiny)
    return {
        "maximum_absolute_difference": float(np.max(difference)),
        "maximum_relative_difference": float(np.max(difference / denominator)),
    }


def require_close(current, reference, label, relative_tolerance, absolute_tolerance):
    if current.shape != reference.shape:
        raise ValueError(
            "{} shape mismatch: {} versus {}".format(
                label, current.shape, reference.shape
            )
        )
    summary = difference_summary(current, reference)
    summary["relative_tolerance"] = relative_tolerance
    summary["absolute_tolerance"] = absolute_tolerance
    summary["passed"] = bool(
        np.allclose(
            current,
            reference,
            rtol=relative_tolerance,
            atol=absolute_tolerance,
        )
    )
    if not summary["passed"]:
        raise ValueError("{} exceeds comparison tolerance".format(label))
    return summary


def file_record(path):
    path = Path(path).expanduser().resolve()
    return {
        "path": str(path),
        "size_bytes": path.stat().st_size,
        "sha256": sha256(path),
    }


def write_json(path, value, overwrite):
    path = Path(path).expanduser().resolve()
    if path.exists() and not overwrite:
        raise FileExistsError("Output exists; pass --overwrite: {}".format(path))
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_text(json.dumps(value, indent=2) + "\n", encoding="utf-8")
    temporary.replace(path)


def parse_args():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--direct-directory", required=True, type=Path)
    parser.add_argument("--historical-experiment", required=True, type=Path)
    parser.add_argument("--historical-theory", required=True, type=Path)
    parser.add_argument("--historical-likelihood-root", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--table-rtol", type=float, default=5.0e-6)
    parser.add_argument("--table-atol", type=float, default=1.0e-8)
    parser.add_argument("--likelihood-atol", type=float, default=1.0e-8)
    parser.add_argument("--overwrite", action="store_true")
    return parser.parse_args()


def main():
    args = parse_args()
    direct = args.direct_directory.expanduser().resolve()
    direct_experiment_path = direct / "ExpDATA.txt"
    direct_theory_path = direct / "BUUDATA.txt"
    direct_likelihood_path = direct / "likelihood_values.tsv"

    direct_experiment = load_table(direct_experiment_path, 3)
    historical_experiment = load_table(args.historical_experiment, 3)
    direct_theory = load_table(direct_theory_path, 6)
    historical_theory = load_table(args.historical_theory, 6)
    direct_likelihood = load_table(direct_likelihood_path, 2)
    historical_likelihood = load_historical_likelihood_root(
        args.historical_likelihood_root
    )

    if direct_experiment.shape != (25, 3):
        raise ValueError("Direct ExpDATA.txt must have shape 25x3")
    if direct_theory.shape != (99, 6):
        raise ValueError("Direct BUUDATA.txt must have shape 99x6")
    if direct_likelihood.shape != (9, 2):
        raise ValueError("Direct likelihood_values.tsv must have shape 9x2")

    corrected_historical_experiment = historical_experiment.copy()
    corrected_historical_experiment[:, 2] /= DOPPLER_FACTOR
    comparisons = {
        "experiment_energy_and_counts": require_close(
            direct_experiment[:, :2],
            corrected_historical_experiment[:, :2],
            "experiment energy and counts",
            args.table_rtol,
            args.table_atol,
        ),
        "experiment_corrected_statistical_error": require_close(
            direct_experiment[:, 2],
            corrected_historical_experiment[:, 2],
            "experiment corrected statistical error",
            args.table_rtol,
            args.table_atol,
        ),
        "display_theory": require_close(
            direct_theory,
            historical_theory,
            "display theory",
            args.table_rtol,
            args.table_atol,
        ),
        "likelihood_hmt_grid": require_close(
            direct_likelihood[:, 0],
            historical_likelihood[:, 0],
            "likelihood HMT grid",
            0.0,
            1.0e-12,
        ),
        "absolute_log_likelihood": require_close(
            direct_likelihood[:, 1],
            historical_likelihood[:, 1],
            "absolute log likelihood",
            0.0,
            args.likelihood_atol,
        ),
    }

    report = {
        "schema_version": 1,
        "status": "passed",
        "definition": {
            "historical_error_correction_divisor": DOPPLER_FACTOR,
            "display_rebin_factor": 4,
            "likelihood_rebin_factor": 2,
            "likelihood_range_cm_mev": [35.0, 100.0],
            "hmt_percent": HMT_PERCENT.tolist(),
        },
        "inputs": {
            "direct_experiment": file_record(direct_experiment_path),
            "direct_theory": file_record(direct_theory_path),
            "direct_likelihood": file_record(direct_likelihood_path),
            "historical_experiment": file_record(args.historical_experiment),
            "historical_theory": file_record(args.historical_theory),
            "historical_likelihood_root": file_record(
                args.historical_likelihood_root
            ),
        },
        "comparisons": comparisons,
    }
    write_json(args.output, report, args.overwrite)
    print("Fast-background direct/historical comparison passed.")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception as error:
        print("ERROR: {}".format(error), file=sys.stderr)
        sys.exit(1)
