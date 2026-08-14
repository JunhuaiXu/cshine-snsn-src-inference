#!/usr/bin/env python3
"""Build fast-coincidence display tables and HMT likelihood from M11."""

import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys

from validate_fast_background_handoff import validate_handoff


ROOT = Path(__file__).resolve().parents[1]
MACRO = ROOT / "analysis" / "hmt_inference" / "RunFastBackgroundInference.C"
DOPPLER_FACTOR = 1.04631
THEORY_SCALE_PER_MEV = 1.7e9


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
    completed = subprocess.run(
        [executable, "--version"],
        universal_newlines=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        check=False,
    )
    return completed.stdout.strip() if completed.returncode == 0 else None


def table_shape(path, columns):
    rows = []
    for line in path.read_text(encoding="utf-8").splitlines():
        if line.strip() and not line.lstrip().startswith("#"):
            fields = line.split()
            if len(fields) != columns:
                raise ValueError(
                    "{} must have {} columns".format(path.name, columns)
                )
            for value in fields:
                parsed = float(value)
                if not (float("-inf") < parsed < float("inf")):
                    raise ValueError("{} contains a non-finite value".format(path))
            rows.append(fields)
    if not rows:
        raise ValueError("Generated table is empty: {}".format(path))
    return len(rows), columns


def resolve_handoff_artifact(descriptor_path):
    descriptor = json.loads(descriptor_path.read_text(encoding="utf-8"))
    relative = Path(descriptor["artifact"]["relative_path"])
    return (descriptor_path.parent / relative).resolve()


def parse_args():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--handoff", required=True, type=Path)
    parser.add_argument("--theory", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--theory-sha256", default="")
    parser.add_argument(
        "--theory-scale-per-mev", type=float, default=THEORY_SCALE_PER_MEV
    )
    parser.add_argument("--root-executable", default="root")
    parser.add_argument("--prepare-only", action="store_true")
    parser.add_argument("--overwrite", action="store_true")
    return parser.parse_args()


def main():
    args = parse_args()
    handoff = args.handoff.expanduser().resolve()
    theory = args.theory.expanduser().resolve()
    output = args.output.expanduser().resolve()
    if not handoff.is_file():
        raise FileNotFoundError("Missing M11 handoff descriptor: {}".format(handoff))
    if not theory.is_file():
        raise FileNotFoundError("Missing folded-theory ROOT file: {}".format(theory))
    if args.theory_scale_per_mev <= 0.0:
        raise ValueError("--theory-scale-per-mev must be positive")
    if output.exists() and any(output.iterdir()) and not args.overwrite:
        raise FileExistsError(
            "Output directory is not empty; pass --overwrite: {}".format(output)
        )

    handoff_record = validate_handoff(handoff)
    spectrum = resolve_handoff_artifact(handoff)
    theory_digest = sha256(theory)
    if args.theory_sha256 and theory_digest != args.theory_sha256.lower():
        raise ValueError("Theory ROOT SHA-256 does not match --theory-sha256")

    output.mkdir(parents=True, exist_ok=True)
    metadata_path = output / "run_metadata.json"
    metadata = {
        "schema_version": 1,
        "created_utc": datetime.now(timezone.utc).isoformat(),
        "status": "prepared-only" if args.prepare_only else "running",
        "handoff": {
            "path": str(handoff),
            "sha256": sha256(handoff),
            "validation": handoff_record,
        },
        "spectrum": {
            "path": str(spectrum),
            "sha256": sha256(spectrum),
            "size_bytes": spectrum.stat().st_size,
            "object": "histDiff",
            "class": "TH1D",
        },
        "theory": {
            "path": str(theory),
            "sha256": theory_digest,
            "size_bytes": theory.stat().st_size,
            "tree": "tree",
            "branches": ["energies_cm", "counts_cm", "HMT_rate"],
        },
        "configuration": {
            "input_axis_mev": [0.0, 200.0],
            "input_bins": 200,
            "retained_lab_range_mev": [0.0, 100.0],
            "doppler_factor": DOPPLER_FACTOR,
            "display_rebin_factor": 4,
            "display_statistical_error_frame": "center-of-mass",
            "theory_display_hmt_percent": [0, 10, 20, 30, 40],
            "theory_scale_per_mev": args.theory_scale_per_mev,
            "theory_display_scale": args.theory_scale_per_mev * 4.0,
            "likelihood_rebin_factor": 2,
            "likelihood_range_cm_mev": [35.0, 100.0],
            "likelihood_hmt_percent": list(range(0, 41, 5)),
            "likelihood_positive_count_condition": "n_i > 0",
        },
        "root_version": root_version(),
    }
    metadata_path.write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    if args.prepare_only:
        print("Prepared fast-background inputs in {}".format(output))
        return 0

    root_executable = shutil.which(args.root_executable)
    if not root_executable:
        raise FileNotFoundError("Cannot find ROOT executable: {}".format(args.root_executable))
    expression = '{}("{}","{}","{}",{:.17g},{})'.format(
        cpp_string(MACRO),
        cpp_string(spectrum),
        cpp_string(theory),
        cpp_string(output),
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

    required = {
        "experiment": (output / "ExpDATA.txt", 25, 3),
        "theory": (output / "BUUDATA.txt", 99, 6),
        "likelihood": (output / "likelihood_values.tsv", 9, 2),
    }
    output_records = {}
    for name, (path, rows, columns) in required.items():
        if not path.is_file():
            raise RuntimeError("ROOT returned success but output is missing: {}".format(path))
        actual = table_shape(path, columns)
        if actual != (rows, columns):
            raise RuntimeError(
                "{} must have shape {}x{}".format(path.name, rows, columns)
            )
        output_records[name] = {
            "path": str(path),
            "sha256": sha256(path),
            "size_bytes": path.stat().st_size,
            "rows": rows,
            "columns": columns,
        }
    nonpositive = output / "nonpositive_bins.tsv"
    if not nonpositive.is_file():
        raise RuntimeError("Missing nonpositive-bin report: {}".format(nonpositive))
    output_records["nonpositive_bins"] = {
        "path": str(nonpositive),
        "sha256": sha256(nonpositive),
        "size_bytes": nonpositive.stat().st_size,
    }
    metadata["outputs"] = output_records
    metadata["status"] = "completed"
    metadata_path.write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    print("Completed fast-background inference in {}".format(output))
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception as error:
        print("ERROR: {}".format(error), file=sys.stderr)
        sys.exit(1)
