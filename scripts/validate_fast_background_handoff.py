#!/usr/bin/env python3
"""Validate the M11 fast-spectrum handoff before SRC inference."""

import argparse
import hashlib
import json
from pathlib import Path
import re
import sys


CONTRACT_ID = "cshine.gamma.fast-coincidence-observed-spectrum.v1"
SHA256_PATTERN = re.compile(r"^[0-9a-f]{64}$")


def sha256_file(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def require_equal(actual, expected, label):
    if actual != expected:
        raise ValueError(
            "{} must be {!r}, found {!r}".format(label, expected, actual)
        )


def validate_handoff(descriptor_path):
    descriptor_path = Path(descriptor_path).expanduser().resolve()
    if not descriptor_path.is_file():
        raise FileNotFoundError(
            "fast-background handoff descriptor not found: {}".format(
                descriptor_path
            )
        )
    descriptor = json.loads(descriptor_path.read_text(encoding="utf-8"))
    require_equal(descriptor.get("schema_version"), 1, "schema_version")
    require_equal(descriptor.get("contract_id"), CONTRACT_ID, "contract_id")

    producer = descriptor.get("producer", {})
    require_equal(
        producer.get("repository"),
        "cshine-snsn-gamma-calibration",
        "producer.repository",
    )
    require_equal(producer.get("stage"), "M11", "producer.stage")
    require_equal(
        producer.get("route"),
        "fast-coincidence-random-window-subtraction",
        "producer.route",
    )

    artifact = descriptor.get("artifact", {})
    relative_path = Path(str(artifact.get("relative_path", "")))
    if not relative_path.parts or relative_path.is_absolute() or ".." in relative_path.parts:
        raise ValueError("artifact.relative_path must be a safe relative path")
    spectrum_path = (descriptor_path.parent / relative_path).resolve()
    if descriptor_path.parent not in spectrum_path.parents:
        raise ValueError("artifact path escapes the handoff directory")
    if not spectrum_path.is_file():
        raise FileNotFoundError(
            "handoff ROOT artifact not found: {}".format(spectrum_path)
        )

    expected_artifact = {
        "root_object": "histDiff",
        "root_class": "TH1D",
        "frame": "laboratory",
        "energy_unit": "MeV",
        "bin_count": 200,
        "energy_min_mev": 0.0,
        "energy_max_mev": 200.0,
        "flow_bins_retained": True,
        "negative_regular_bins_allowed": True,
        "bin_errors": "independent-poisson-signal-plus-random-window",
    }
    for key, expected in expected_artifact.items():
        require_equal(artifact.get(key), expected, "artifact.{}".format(key))

    expected_size = artifact.get("size_bytes")
    if not isinstance(expected_size, int) or expected_size < 1:
        raise ValueError("artifact.size_bytes must be a positive integer")
    require_equal(spectrum_path.stat().st_size, expected_size, "artifact.size_bytes")
    expected_sha256 = str(artifact.get("sha256", ""))
    if not SHA256_PATTERN.fullmatch(expected_sha256):
        raise ValueError("artifact.sha256 must be 64 lowercase hexadecimal digits")
    actual_sha256 = sha256_file(spectrum_path)
    require_equal(actual_sha256, expected_sha256, "artifact.sha256")

    selection = descriptor.get("selection", {})
    expected_selection = {
        "excluded_trigger_interval": "835<TDC_Gamma_Trig_list[18]<850",
        "signal_window_ns": [-350.0, -50.0],
        "random_window_ns": [50.0, 350.0],
        "window_boundaries": "inclusive",
        "random_background_scale": 1.0,
        "central_core_indices": [5, 6, 9, 10],
        "side_core_indices": [4, 7, 8, 11, 13, 14],
        "side_core_requirement": "count_veto==0",
    }
    for key, expected in expected_selection.items():
        require_equal(selection.get(key), expected, "selection.{}".format(key))

    consumer = descriptor.get("consumer_boundary", {})
    require_equal(
        consumer.get("repository"),
        "cshine-snsn-src-inference",
        "consumer_boundary.repository",
    )
    require_equal(
        consumer.get("producer_does_not_apply"),
        [
            "center-of-mass transformation",
            "detector-response folding",
            "likelihood evaluation",
            "HMT fitting",
        ],
        "consumer_boundary.producer_does_not_apply",
    )
    return {
        "status": "validated",
        "contract_id": CONTRACT_ID,
        "descriptor_sha256": sha256_file(descriptor_path),
        "artifact_relative_path": relative_path.as_posix(),
        "artifact_size_bytes": expected_size,
        "artifact_sha256": actual_sha256,
        "root_object": artifact["root_object"],
        "root_class": artifact["root_class"],
        "frame": artifact["frame"],
    }


def write_json(path, value, overwrite=False):
    path = Path(path).expanduser().resolve()
    if path.exists() and not overwrite:
        raise FileExistsError(
            "output exists; pass --overwrite to replace it: {}".format(path)
        )
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_text(
        json.dumps(value, indent=2, sort_keys=True) + "\n", encoding="utf-8"
    )
    temporary.replace(path)


def parse_args():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--handoff", required=True, help="M11 handoff JSON")
    parser.add_argument("--output", help="optional validation-record JSON")
    parser.add_argument("--overwrite", action="store_true")
    return parser.parse_args()


def main():
    args = parse_args()
    try:
        result = validate_handoff(args.handoff)
        if args.output:
            write_json(args.output, result, args.overwrite)
        print(json.dumps(result, indent=2, sort_keys=True))
        return 0
    except Exception as error:
        print("validate_fast_background_handoff: {}".format(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
