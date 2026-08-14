#!/usr/bin/env python3
"""Data-free checks for the frozen weighted quadratic HMT fit."""

import importlib.util
from pathlib import Path
import sys

import numpy as np


ROOT = Path(__file__).resolve().parents[1]
MODULE_PATH = ROOT / "analysis" / "hmt_inference" / "fit_hmt_likelihood.py"
SPEC = importlib.util.spec_from_file_location("fit_hmt_likelihood", str(MODULE_PATH))
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


def assert_close(actual, expected, tolerance=1e-10):
    if abs(actual - expected) > tolerance:
        raise AssertionError("{} != {}".format(actual, expected))


def main():
    x = MODULE.HMT_PERCENT
    likelihood = 50.0 - 0.125 * (x - 20.0) ** 2
    uncertainty = np.ones_like(x)
    uncertainty[0] = 0.0
    result = MODULE.fit_likelihood_table(likelihood, uncertainty)

    assert_close(result["vertex_percent"], 20.0)
    assert_close(result["maximum_delta_log_likelihood"], 50.0)
    assert_close(result["null_hypothesis"]["fitted_null_delta_log_likelihood"], 0.0)
    assert_close(result["null_hypothesis"]["q0"], 100.0)
    assert_close(result["null_hypothesis"]["asymptotic_significance_sigma"], 10.0)
    if not result["null_hypothesis"]["exceeds_five_sigma"]:
        raise AssertionError("synthetic ten-sigma null was not identified")
    expected_half_widths = {
        1: np.sqrt(0.5 / 0.125),
        3: np.sqrt(4.5 / 0.125),
        5: np.sqrt(12.5 / 0.125),
    }
    for interval in result["intervals"]:
        expected = expected_half_widths[interval["sigma_level"]]
        assert_close(interval["half_width_percent"], expected)
        assert_close(interval["lower_percent"], 20.0 - expected)
        assert_close(interval["upper_percent"], 20.0 + expected)

    # The published null prescription evaluates the fitted curve at 0%, not
    # the scanned point that defines the relative-likelihood origin.
    changed_reference = likelihood.copy()
    changed_reference[0] = -1000.0
    changed_result = MODULE.fit_likelihood_table(changed_reference, uncertainty)
    assert_close(changed_result["null_hypothesis"]["q0"], 100.0)
    assert_close(
        changed_result["null_hypothesis"]["scanned_reference_delta_log_likelihood"],
        -1000.0,
    )

    try:
        MODULE.fit_likelihood_table(likelihood, np.zeros_like(x))
    except ValueError:
        pass
    else:
        raise AssertionError("nonpositive fitted uncertainty was not rejected")

    print("HMT likelihood fit tests passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
