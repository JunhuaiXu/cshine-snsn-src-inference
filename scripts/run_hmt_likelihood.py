#!/usr/bin/env python3
"""Validate, register, and run the frozen nine-spectrum HMT likelihood."""

import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import shutil
import subprocess
import sys
from datetime import datetime, timezone


ROOT = Path(__file__).resolve().parents[1]
MACRO = ROOT / "analysis" / "hmt_inference" / "RunShapeLikelihood.C"
EXPECTED = [
    (0, "central_0308_linear", "center", "0308", "Linear"),
    (1, "variation_0303_linear", "variation", "0303", "Linear"),
    (2, "variation_0305_linear", "variation", "0305", "Linear"),
    (3, "variation_0308_thu04", "variation", "0308", "THU04"),
    (4, "variation_0303_thu04", "variation", "0303", "THU04"),
    (5, "variation_0305_thu04", "variation", "0305", "THU04"),
    (6, "variation_0308_thu02", "variation", "0308", "THU02"),
    (7, "variation_0303_thu02", "variation", "0303", "THU02"),
    (8, "variation_0305_thu02", "variation", "0305", "THU02"),
]
FIELDS = [
    "order",
    "spectrum_id",
    "role",
    "calibration_date",
    "high_energy_relation",
    "path",
    "sha256",
    "size_bytes",
]


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def read_manifest(path):
    lines = []
    for line in path.read_text(encoding="utf-8").splitlines():
        if line.strip() and not line.lstrip().startswith("#"):
            lines.append(line)
    reader = csv.DictReader(io.StringIO("\n".join(lines)), delimiter="\t")
    if reader.fieldnames != FIELDS:
        raise ValueError("Manifest header must be: {}".format("\t".join(FIELDS)))
    rows = list(reader)
    if len(rows) != len(EXPECTED):
        raise ValueError("Manifest must contain exactly nine spectra")

    registered = []
    for row, expected in zip(rows, EXPECTED):
        actual = (
            int(row["order"]),
            row["spectrum_id"],
            row["role"],
            row["calibration_date"],
            row["high_energy_relation"],
        )
        if actual != expected:
            raise ValueError(
                "Frozen spectrum order mismatch: expected {}, got {}".format(
                    expected, actual
                )
            )
        raw_path = Path(row["path"])
        resolved = raw_path if raw_path.is_absolute() else path.parent / raw_path
        resolved = resolved.resolve()
        if not resolved.is_file():
            raise FileNotFoundError("Missing experimental input: {}".format(resolved))
        digest = sha256(resolved)
        size = resolved.stat().st_size
        expected_digest = row["sha256"].strip().lower()
        expected_size = row["size_bytes"].strip().lower()
        if expected_digest not in {"", "auto"} and digest != expected_digest:
            raise ValueError("SHA-256 mismatch for {}".format(resolved))
        if expected_size not in {"", "auto"} and size != int(expected_size):
            raise ValueError("Size mismatch for {}".format(resolved))
        registered.append(
            {
                "order": actual[0],
                "spectrum_id": actual[1],
                "role": actual[2],
                "calibration_date": actual[3],
                "high_energy_relation": actual[4],
                "path": str(resolved),
                "sha256": digest,
                "size_bytes": size,
            }
        )
    return registered


def write_runtime_manifest(path, rows):
    with path.open("w", encoding="utf-8", newline="") as stream:
        writer = csv.DictWriter(
            stream, fieldnames=FIELDS, delimiter="\t", lineterminator="\n"
        )
        writer.writeheader()
        writer.writerows(rows)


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


def parse_args():
    parser = argparse.ArgumentParser(
        description="Run the frozen nine-spectrum HMT shape likelihood."
    )
    parser.add_argument("--spectra", required=True, type=Path)
    parser.add_argument("--theory", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--theory-sha256", default="")
    parser.add_argument("--root-executable", default="root")
    parser.add_argument("--overwrite", action="store_true")
    parser.add_argument(
        "--prepare-only",
        action="store_true",
        help="validate files and write registered metadata without invoking ROOT",
    )
    return parser.parse_args()


def main():
    args = parse_args()
    manifest = args.spectra.resolve()
    theory = args.theory.resolve()
    output = args.output.resolve()
    if not manifest.is_file():
        raise FileNotFoundError("Missing spectrum manifest: {}".format(manifest))
    if not theory.is_file():
        raise FileNotFoundError("Missing theory ROOT file: {}".format(theory))
    if output.exists() and any(output.iterdir()) and not args.overwrite:
        raise FileExistsError(
            "Output directory is not empty; pass --overwrite to replace results: {}".format(
                output
            )
        )

    spectra = read_manifest(manifest)
    theory_digest = sha256(theory)
    if args.theory_sha256 and theory_digest != args.theory_sha256.lower():
        raise ValueError("Theory ROOT SHA-256 does not match --theory-sha256")
    output.mkdir(parents=True, exist_ok=True)
    runtime_manifest = output / "registered_spectra.tsv"
    write_runtime_manifest(runtime_manifest, spectra)

    metadata = {
        "schema_version": 1,
        "created_utc": datetime.now(timezone.utc).isoformat(),
        "status": "prepared-only" if args.prepare_only else "running",
        "source_manifest": str(manifest),
        "runtime_manifest": str(runtime_manifest),
        "theory": {
            "path": str(theory),
            "sha256": theory_digest,
            "size_bytes": theory.stat().st_size,
            "tree": "tree",
            "branches": ["energies_cm", "counts_cm", "HMT_rate"],
        },
        "spectra": spectra,
        "configuration": {
            "histogram": "histDiff",
            "input_axis_mev": [0.0, 200.0],
            "input_bins": 200,
            "likelihood_rebin_factor": 2,
            "retained_lab_range_mev": [0.0, 100.0],
            "doppler_factor": 1.04631,
            "likelihood_range_cm_mev": [35.0, 100.0],
            "hmt_percent": list(range(0, 41, 5)),
            "systematic_variations": 8,
            "sample_standard_deviation_denominator": 7,
        },
        "root_version": root_version(),
    }
    metadata_path = output / "run_metadata.json"
    metadata_path.write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    if args.prepare_only:
        print("Prepared registered inputs in {}".format(output))
        return 0

    root_executable = shutil.which(args.root_executable)
    if not root_executable:
        raise FileNotFoundError("Cannot find ROOT executable: {}".format(args.root_executable))
    expression = '{}("{}","{}","{}",{},"{}")'.format(
        cpp_string(MACRO),
        cpp_string(runtime_manifest),
        cpp_string(theory),
        cpp_string(output),
        "true" if args.overwrite else "false",
        theory_digest,
    )
    command = [root_executable, "-l", "-b", "-q", expression]
    metadata["command"] = command
    metadata_path.write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    completed = subprocess.run(command, cwd=str(ROOT), check=False)
    metadata["returncode"] = completed.returncode
    metadata["status"] = "completed" if completed.returncode == 0 else "failed"
    metadata_path.write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    if completed.returncode != 0:
        return completed.returncode

    required = [
        output / "likelihood_summary.root",
        output / "flikeDATA.txt",
        output / "likelihood_values.tsv",
        output / "nonpositive_bins.tsv",
    ]
    required.extend(
        output / row["spectrum_id"] / "SpectrumAndLikeFunc.root"
        for row in spectra
    )
    missing = [str(path) for path in required if not path.is_file()]
    if missing:
        metadata["status"] = "failed-output-check"
        metadata["missing_outputs"] = missing
        metadata_path.write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
        raise RuntimeError("ROOT returned success but outputs are missing: {}".format(missing))
    print("Completed nine-spectrum likelihood in {}".format(output))
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception as error:
        print("ERROR: {}".format(error), file=sys.stderr)
        sys.exit(1)
