#!/usr/bin/env python3
"""Fit the published HMT likelihood points with the frozen quadratic recipe."""

import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import sys

import numpy as np


HMT_PERCENT = np.arange(0.0, 45.0, 5.0)
FIT_MIN_PERCENT = 5.0
FIT_MAX_PERCENT = 35.0
LIKELIHOOD_DROPS = ((1, 0.5), (3, 4.5), (5, 12.5))
NULL_HYPOTHESIS_PERCENT = 0.0
FIVE_SIGMA_Q0_THRESHOLD = 25.0


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def read_likelihood_table(path):
    values = np.loadtxt(str(path), dtype=float)
    if values.shape != (9, 2):
        raise ValueError("Likelihood table must contain exactly nine rows and two columns")
    if not np.all(np.isfinite(values)):
        raise ValueError("Likelihood table contains a non-finite value")
    if abs(values[0, 0]) > 1.0e-12:
        raise ValueError("The 0% likelihood reference point must be zero")
    if values[0, 1] != 0.0:
        raise ValueError("The 0% reference point must have zero systematic uncertainty")
    return values[:, 0], values[:, 1]


def interval_for_drop(coefficients, vertex, maximum, drop):
    a, b, c = coefficients
    target = maximum - drop
    discriminant = b * b - 4.0 * a * (c - target)
    if discriminant < 0.0:
        raise ValueError("Quadratic does not cross the requested likelihood level")
    root = np.sqrt(discriminant)
    crossings = np.sort(
        np.asarray(
            [(-b - root) / (2.0 * a), (-b + root) / (2.0 * a)],
            dtype=float,
        )
    )
    return {
        "drop_delta_log_likelihood": float(drop),
        "lower_percent": float(crossings[0]),
        "upper_percent": float(crossings[1]),
        "half_width_percent": float((crossings[1] - crossings[0]) / 2.0),
        "center_offset_percent": float(
            max(abs(crossings[0] - vertex), abs(crossings[1] - vertex))
        ),
    }


def evaluate_null_hypothesis(
    coefficients, vertex, maximum, scanned_null_delta_log_likelihood
):
    """Evaluate the published fitted-boundary null-hypothesis prescription.

    The quadratic is determined only from the 5--35% points.  The null value is
    therefore the fitted curve evaluated at the physical boundary R_HMT=0,
    not the scanned 0% point used to define the relative-likelihood origin.
    """
    coefficients = np.asarray(coefficients, dtype=float)
    if coefficients.shape != (3,) or not np.all(np.isfinite(coefficients)):
        raise ValueError("Null-hypothesis evaluation needs three finite coefficients")
    if not np.isfinite(vertex) or not np.isfinite(maximum):
        raise ValueError("Null-hypothesis evaluation received a non-finite fit")
    if not np.isfinite(scanned_null_delta_log_likelihood):
        raise ValueError("The scanned null likelihood is not finite")

    fitted_null = float(np.polyval(coefficients, NULL_HYPOTHESIS_PERCENT))
    q0 = 2.0 * (float(maximum) - fitted_null)
    if q0 < 0.0 and abs(q0) < 1.0e-12:
        q0 = 0.0
    if q0 < 0.0:
        raise ValueError("The fitted null likelihood exceeds the fitted maximum")
    significance = float(np.sqrt(q0))
    return {
        "null_hmt_percent": NULL_HYPOTHESIS_PERCENT,
        "fit_range_percent": [FIT_MIN_PERCENT, FIT_MAX_PERCENT],
        "boundary_evaluation": "quadratic fit extrapolated to R_HMT=0%",
        "scanned_reference_delta_log_likelihood": float(
            scanned_null_delta_log_likelihood
        ),
        "fitted_null_delta_log_likelihood": fitted_null,
        "fitted_maximum_delta_log_likelihood": float(maximum),
        "q0": float(q0),
        "asymptotic_mapping": "Z = sqrt(q0)",
        "asymptotic_significance_sigma": significance,
        "five_sigma_q0_threshold": FIVE_SIGMA_Q0_THRESHOLD,
        "exceeds_five_sigma": bool(q0 > FIVE_SIGMA_Q0_THRESHOLD),
    }


def fit_likelihood_table(log_likelihood, systematic_uncertainty):
    log_likelihood = np.asarray(log_likelihood, dtype=float)
    systematic_uncertainty = np.asarray(systematic_uncertainty, dtype=float)
    if log_likelihood.shape != HMT_PERCENT.shape:
        raise ValueError("Likelihood input must contain the nine HMT scan points")
    if systematic_uncertainty.shape != HMT_PERCENT.shape:
        raise ValueError("Systematic input must contain the nine HMT scan points")
    if not np.all(np.isfinite(log_likelihood)) or not np.all(
        np.isfinite(systematic_uncertainty)
    ):
        raise ValueError("Likelihood fit input contains a non-finite value")
    mask = (HMT_PERCENT >= FIT_MIN_PERCENT) & (HMT_PERCENT <= FIT_MAX_PERCENT)
    x_fit = HMT_PERCENT[mask]
    y_fit = log_likelihood[mask]
    sigma_fit = systematic_uncertainty[mask]
    if np.any(sigma_fit <= 0.0):
        raise ValueError("Every fitted likelihood point must have positive uncertainty")

    weights = 1.0 / sigma_fit
    coefficients, covariance = np.polyfit(
        x_fit, y_fit, 2, w=weights, cov=True
    )
    a, b, c = coefficients
    if a >= 0.0:
        raise ValueError("The fitted likelihood quadratic must open downward")

    vertex = -b / (2.0 * a)
    maximum = float(np.polyval(coefficients, vertex))
    derivative_a = b / (2.0 * a * a)
    derivative_b = -1.0 / (2.0 * a)
    vertex_variance = (
        derivative_a * derivative_a * covariance[0, 0]
        + derivative_b * derivative_b * covariance[1, 1]
        + 2.0 * derivative_a * derivative_b * covariance[0, 1]
    )
    if vertex_variance < 0.0 and abs(vertex_variance) < 1e-12:
        vertex_variance = 0.0
    if vertex_variance < 0.0:
        raise ValueError("Propagated vertex variance is negative")

    intervals = []
    for sigma_level, drop in LIKELIHOOD_DROPS:
        interval = interval_for_drop(coefficients, vertex, maximum, drop)
        interval["sigma_level"] = sigma_level
        intervals.append(interval)

    null_hypothesis = evaluate_null_hypothesis(
        coefficients, vertex, maximum, log_likelihood[0]
    )

    return {
        "fit_hmt_percent": x_fit.tolist(),
        "fit_delta_log_likelihood": y_fit.tolist(),
        "fit_systematic_uncertainty": sigma_fit.tolist(),
        "fit_weights": weights.tolist(),
        "quadratic_coefficients": {
            "a": float(a),
            "b": float(b),
            "c": float(c),
        },
        "coefficient_covariance": covariance.tolist(),
        "vertex_percent": float(vertex),
        "vertex_fit_sigma_percent": float(np.sqrt(vertex_variance)),
        "maximum_delta_log_likelihood": maximum,
        "intervals": intervals,
        "null_hypothesis": null_hypothesis,
    }


def write_interval_table(path, intervals):
    with path.open("w", encoding="utf-8", newline="") as stream:
        stream.write(
            "sigma_level\tdrop_delta_log_likelihood\tlower_percent\t"
            "upper_percent\thalf_width_percent\tcenter_offset_percent\n"
        )
        for item in intervals:
            stream.write(
                "{sigma_level}\t{drop_delta_log_likelihood:.17g}\t"
                "{lower_percent:.17g}\t{upper_percent:.17g}\t"
                "{half_width_percent:.17g}\t{center_offset_percent:.17g}\n".format(
                    **item
                )
            )


def parse_args():
    parser = argparse.ArgumentParser(
        description="Apply the frozen 5--35% weighted quadratic HMT fit."
    )
    parser.add_argument("--input", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--overwrite", action="store_true")
    return parser.parse_args()


def main():
    args = parse_args()
    input_path = args.input.resolve()
    output_dir = args.output.resolve()
    if not input_path.is_file():
        raise FileNotFoundError("Missing likelihood table: {}".format(input_path))

    summary_path = output_dir / "hmt_fit_summary.json"
    interval_path = output_dir / "hmt_confidence_intervals.tsv"
    existing = [path for path in (summary_path, interval_path) if path.exists()]
    if existing and not args.overwrite:
        raise FileExistsError(
            "Fit output exists; pass --overwrite to replace: {}".format(existing[0])
        )

    log_likelihood, systematic_uncertainty = read_likelihood_table(input_path)
    result = fit_likelihood_table(log_likelihood, systematic_uncertainty)
    result.update(
        {
            "schema_version": 2,
            "created_utc": datetime.now(timezone.utc).isoformat(),
            "input": {
                "path": str(input_path),
                "sha256": sha256(input_path),
                "size_bytes": input_path.stat().st_size,
                "columns": [
                    "delta_log_likelihood",
                    "systematic_standard_deviation",
                ],
            },
            "configuration": {
                "hmt_percent": HMT_PERCENT.tolist(),
                "fit_range_percent": [FIT_MIN_PERCENT, FIT_MAX_PERCENT],
                "polynomial_degree": 2,
                "numpy_polyfit_weight": "1 / systematic_standard_deviation",
                "numpy_polyfit_covariance": "scaled default (cov=True)",
                "likelihood_drops": [item[1] for item in LIKELIHOOD_DROPS],
                "null_hypothesis_percent": NULL_HYPOTHESIS_PERCENT,
                "null_test_statistic": "q0 = 2 * (f(R_hat) - f(0))",
                "null_significance_mapping": "Z = sqrt(q0)",
            },
            "software": {"python": sys.version.split()[0], "numpy": np.__version__},
            "published_rounding": {
                "best_fit_percent": round(result["vertex_percent"], 1),
                "one_sigma_half_width_percent": round(
                    result["intervals"][0]["half_width_percent"], 1
                ),
                "vertex_fit_sigma_percent": round(
                    result["vertex_fit_sigma_percent"], 1
                ),
                "null_hypothesis_significance": ">5 sigma"
                if result["null_hypothesis"]["exceeds_five_sigma"]
                else "not greater than 5 sigma",
            },
        }
    )

    output_dir.mkdir(parents=True, exist_ok=True)
    summary_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    write_interval_table(interval_path, result["intervals"])
    print(
        "Best-fit HMT = {:.10f}% ; 1 sigma half-width = {:.10f}% ; "
        "vertex fit sigma = {:.10f}% ; null significance = {:.10f} sigma".format(
            result["vertex_percent"],
            result["intervals"][0]["half_width_percent"],
            result["vertex_fit_sigma_percent"],
            result["null_hypothesis"]["asymptotic_significance_sigma"],
        )
    )
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception as error:
        print("ERROR: {}".format(error), file=sys.stderr)
        sys.exit(1)
