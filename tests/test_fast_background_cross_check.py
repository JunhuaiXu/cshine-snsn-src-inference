#!/usr/bin/env python3
"""Data-independent checks for the fast-background likelihood fit."""

import importlib.util
from pathlib import Path
import unittest

import numpy as np


SCRIPT = (
    Path(__file__).resolve().parents[1]
    / "plotting"
    / "plot_fast_background_cross_check.py"
)
SPEC = importlib.util.spec_from_file_location("fast_background_figure", str(SCRIPT))
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class FastBackgroundFitTest(unittest.TestCase):
    def test_known_parabola(self):
        hmt = MODULE.HMT_SCAN_PERCENT.copy()
        likelihood = 42.0 - 0.08 * (hmt - 18.0) ** 2
        fit = MODULE.fit_fast_likelihood(hmt, likelihood)
        self.assertAlmostEqual(fit["vertex_percent"], 18.0, places=12)
        expected_half_width = np.sqrt(0.5 / 0.08)
        self.assertAlmostEqual(
            fit["intervals"][0]["half_width_percent"],
            expected_half_width,
            places=12,
        )

    def test_scan_grid_is_fixed(self):
        with self.assertRaises(ValueError):
            MODULE.fit_fast_likelihood(
                np.arange(9.0),
                np.arange(9.0),
            )

    def test_statistical_error_jacobian(self):
        table = np.asarray([[10.0, 100.0, 10.0], [20.0, 40.0, 4.0]])
        transformed = MODULE.transform_experiment_errors(table, 2.0)
        np.testing.assert_allclose(transformed[:, :2], table[:, :2])
        np.testing.assert_allclose(transformed[:, 2], [5.0, 2.0])
        np.testing.assert_allclose(table[:, 2], [10.0, 4.0])

    def test_statistical_error_divisor_must_be_positive(self):
        table = np.asarray([[10.0, 100.0, 10.0]])
        with self.assertRaises(ValueError):
            MODULE.transform_experiment_errors(table, 0.0)

    def test_error_column_metadata_distinguishes_direct_and_historical_tables(self):
        self.assertEqual(
            MODULE.experiment_error_column_name(1.0),
            "center_of_mass_statistical_error",
        )
        self.assertEqual(
            MODULE.experiment_error_column_name(1.04631),
            "historical_untransformed_statistical_error",
        )


if __name__ == "__main__":
    unittest.main()
