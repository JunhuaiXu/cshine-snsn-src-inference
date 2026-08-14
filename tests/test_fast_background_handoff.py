#!/usr/bin/env python3
"""Data-independent tests for the fast-spectrum handoff validator."""

import importlib.util
import json
from pathlib import Path
import tempfile
import unittest


SCRIPT = (
    Path(__file__).resolve().parents[1]
    / "scripts"
    / "validate_fast_background_handoff.py"
)
SPEC = importlib.util.spec_from_file_location("fast_handoff", str(SCRIPT))
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


def descriptor_for(spectrum):
    return {
        "schema_version": 1,
        "contract_id": MODULE.CONTRACT_ID,
        "producer": {
            "repository": "cshine-snsn-gamma-calibration",
            "stage": "M11",
            "route": "fast-coincidence-random-window-subtraction",
        },
        "artifact": {
            "relative_path": spectrum.name,
            "size_bytes": spectrum.stat().st_size,
            "sha256": MODULE.sha256_file(spectrum),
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
        },
        "selection": {
            "excluded_trigger_interval": "835<TDC_Gamma_Trig_list[18]<850",
            "signal_window_ns": [-350.0, -50.0],
            "random_window_ns": [50.0, 350.0],
            "window_boundaries": "inclusive",
            "random_background_scale": 1.0,
            "central_core_indices": [5, 6, 9, 10],
            "side_core_indices": [4, 7, 8, 11, 13, 14],
            "side_core_requirement": "count_veto==0",
        },
        "consumer_boundary": {
            "repository": "cshine-snsn-src-inference",
            "producer_does_not_apply": [
                "center-of-mass transformation",
                "detector-response folding",
                "likelihood evaluation",
                "HMT fitting",
            ],
        },
    }


class FastBackgroundHandoffTest(unittest.TestCase):
    def test_valid_handoff(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            spectrum = directory / "spectrum_110.root"
            spectrum.write_bytes(b"synthetic-fast-histdiff")
            descriptor = directory / "observed_spectrum_handoff.json"
            descriptor.write_text(
                json.dumps(descriptor_for(spectrum)), encoding="utf-8"
            )
            result = MODULE.validate_handoff(descriptor)
            self.assertEqual(result["status"], "validated")
            self.assertEqual(result["root_object"], "histDiff")
            self.assertEqual(result["frame"], "laboratory")

    def test_modified_artifact_is_rejected(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            spectrum = directory / "spectrum_110.root"
            spectrum.write_bytes(b"original")
            descriptor = directory / "observed_spectrum_handoff.json"
            descriptor.write_text(
                json.dumps(descriptor_for(spectrum)), encoding="utf-8"
            )
            spectrum.write_bytes(b"changed")
            with self.assertRaises(ValueError):
                MODULE.validate_handoff(descriptor)

    def test_unsafe_relative_path_is_rejected(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            spectrum = directory / "spectrum_110.root"
            spectrum.write_bytes(b"synthetic")
            value = descriptor_for(spectrum)
            value["artifact"]["relative_path"] = "../spectrum_110.root"
            descriptor = directory / "observed_spectrum_handoff.json"
            descriptor.write_text(json.dumps(value), encoding="utf-8")
            with self.assertRaises(ValueError):
                MODULE.validate_handoff(descriptor)


if __name__ == "__main__":
    unittest.main()
