#!/usr/bin/env python3
"""Plot the fast-coincidence spectrum comparison and HMT likelihood.

The left panel migrates the final plotting cell of
``RemoveSSDM2/HMTRatio/TheoreticalExpDraw.ipynb``.  The right panel reads nine
likelihood values and reproduces the historical unweighted quadratic fit over
5--35% HMT.  Inputs may come from the direct M11 downstream producer or from
the registered historical products.  This plotting program performs no event
selection, background subtraction, rebinning, detector folding, or theory
normalization.
"""

import argparse
import hashlib
import json
from pathlib import Path
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


HMT_DISPLAY_PERCENT = np.asarray([0.0, 10.0, 20.0, 30.0, 40.0])
HMT_SCAN_PERCENT = np.arange(0.0, 45.0, 5.0)
COLORS = ("#024163", "#066190", "#000000", "#D98380", "#8E0F31")
LINESTYLES = ("--", "--", "-", "-.", "-.")
LIKELIHOOD_DROPS = (0.5, 4.5, 12.5)
DEFAULT_STATISTICAL_ERROR_DIVISOR = 1.04631


def experiment_error_column_name(divisor):
    """Describe the third input column without obscuring its frame status."""
    if np.isclose(divisor, 1.0, rtol=0.0, atol=1.0e-12):
        return "center_of_mass_statistical_error"
    return "historical_untransformed_statistical_error"


def parse_arguments():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--experiment",
        required=True,
        type=Path,
        help="Three-column ExpDATA.txt: energy, counts, statistical error.",
    )
    parser.add_argument(
        "--theory",
        required=True,
        type=Path,
        help="Six-column BUUDATA.txt: energy plus five folded predictions.",
    )
    likelihood_group = parser.add_mutually_exclusive_group(required=True)
    likelihood_group.add_argument(
        "--likelihood-root",
        type=Path,
        help="Historical SpectrumAndLikeFunc.root containing treeSysErr.",
    )
    likelihood_group.add_argument(
        "--likelihood-table",
        type=Path,
        help="Two-column alternative input: HMT percent and log likelihood.",
    )
    parser.add_argument("--output", required=True, type=Path, help="Output PDF.")
    parser.add_argument(
        "--metadata",
        type=Path,
        help="Optional JSON record of input hashes, likelihood values, and fit.",
    )
    parser.add_argument(
        "--statistical-error-divisor",
        type=float,
        default=DEFAULT_STATISTICAL_ERROR_DIVISOR,
        help=(
            "Divide the third experiment-table column by this factor before "
            "plotting.  The registered historical table contains laboratory-frame "
            "bin errors although its energy and counts were transformed with "
            "E_cm = f E_lab and n_cm = n_lab/f; use f=1.04631 (default).  Use 1 "
            "only for a table whose errors are already in the center-of-mass frame."
            " The direct run_fast_background_inference.py output is already corrected"
            " and must therefore use divisor 1."
        ),
    )
    parser.add_argument(
        "--overwrite",
        action="store_true",
        help="Replace existing output and metadata files.",
    )
    return parser.parse_args()


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as source:
        while True:
            block = source.read(1024 * 1024)
            if not block:
                break
            digest.update(block)
    return digest.hexdigest()


def load_table(path, columns, description):
    path = path.resolve()
    if not path.is_file():
        raise FileNotFoundError("Missing {}: {}".format(description, path))
    table = np.loadtxt(str(path), ndmin=2)
    if table.shape[1] != columns:
        raise ValueError(
            "{} must have {} columns; found {} in {}".format(
                description, columns, table.shape[1], path
            )
        )
    if table.shape[0] < 2 or not np.all(np.isfinite(table)):
        raise ValueError("Malformed {}: {}".format(description, path))
    if np.any(np.diff(table[:, 0]) <= 0.0):
        raise ValueError("First column must increase strictly: {}".format(path))
    return table


def load_experiment(path):
    table = load_table(path, 3, "fast-coincidence experiment table")
    if np.any(table[:, 2] < 0.0):
        raise ValueError("Statistical errors must be non-negative: {}".format(path))
    return table


def transform_experiment_errors(table, divisor):
    """Apply the same count-density Jacobian to the statistical errors."""
    if not np.isfinite(divisor) or divisor <= 0.0:
        raise ValueError("Statistical-error divisor must be positive and finite")
    transformed = np.array(table, dtype=float, copy=True)
    transformed[:, 2] /= divisor
    return transformed


def load_theory(path):
    table = load_table(path, 6, "fast-coincidence folded-theory table")
    if np.any(table[:, 1:] < 0.0):
        raise ValueError("Folded theory values must be non-negative: {}".format(path))
    return table


def validate_likelihood(hmt_percent, log_likelihood):
    hmt_percent = np.asarray(hmt_percent, dtype=float)
    log_likelihood = np.asarray(log_likelihood, dtype=float)
    if hmt_percent.shape != HMT_SCAN_PERCENT.shape:
        raise ValueError("Fast-background likelihood must contain nine points")
    if not np.allclose(hmt_percent, HMT_SCAN_PERCENT, rtol=0.0, atol=1.0e-12):
        raise ValueError("HMT scan must be 0, 5, ..., 40 percent")
    if log_likelihood.shape != hmt_percent.shape or not np.all(
        np.isfinite(log_likelihood)
    ):
        raise ValueError("Likelihood values are missing or non-finite")
    return hmt_percent, log_likelihood


def load_likelihood_table(path):
    table = load_table(path, 2, "fast-coincidence likelihood table")
    return validate_likelihood(table[:, 0], table[:, 1])


def load_likelihood_root(path):
    path = path.resolve()
    if not path.is_file():
        raise FileNotFoundError("Missing fast-coincidence likelihood ROOT file: {}".format(path))
    try:
        import ROOT
    except ImportError as error:
        raise RuntimeError(
            "PyROOT is required for --likelihood-root; use --likelihood-table "
            "only for an explicitly exported two-column copy"
        ) from error

    root_file = ROOT.TFile.Open(str(path), "READ")
    if root_file is None or root_file.IsZombie():
        raise RuntimeError("Cannot open ROOT file: {}".format(path))
    tree = root_file.Get("treeSysErr")
    if tree is None or not tree.InheritsFrom("TTree") or tree.GetEntries() != 1:
        root_file.Close()
        raise RuntimeError("Expected one-entry TTree treeSysErr in {}".format(path))
    if tree.GetBranch("FLikeValue") is None:
        root_file.Close()
        raise RuntimeError("Missing branch treeSysErr:FLikeValue in {}".format(path))
    tree.GetEntry(0)
    values = np.asarray([float(value) for value in tree.FLikeValue], dtype=float)
    root_file.Close()
    return validate_likelihood(HMT_SCAN_PERCENT, values)


def fit_fast_likelihood(hmt_percent, log_likelihood):
    hmt_percent, log_likelihood = validate_likelihood(hmt_percent, log_likelihood)
    fit_mask = (hmt_percent >= 5.0) & (hmt_percent <= 35.0)
    coefficients = np.polyfit(
        hmt_percent[fit_mask], log_likelihood[fit_mask], 2
    )
    quadratic, linear, constant = [float(value) for value in coefficients]
    if quadratic >= 0.0:
        raise ValueError("The fitted likelihood does not have a maximum")
    vertex = -linear / (2.0 * quadratic)
    maximum = float(np.polyval(coefficients, vertex))
    intervals = []
    for sigma_level, drop in zip((1, 3, 5), LIKELIHOOD_DROPS):
        half_width = float(np.sqrt(drop / (-quadratic)))
        intervals.append(
            {
                "sigma_level": sigma_level,
                "drop_delta_log_likelihood": drop,
                "lower_percent": vertex - half_width,
                "upper_percent": vertex + half_width,
                "half_width_percent": half_width,
            }
        )
    return {
        "fit_range_percent": [5.0, 35.0],
        "fit_weight": "unweighted",
        "quadratic_coefficients": {
            "a": quadratic,
            "b": linear,
            "c": constant,
        },
        "vertex_percent": vertex,
        "maximum_log_likelihood": maximum,
        "intervals": intervals,
    }


def ensure_writable(paths, overwrite):
    existing = [path for path in paths if path is not None and path.exists()]
    if existing and not overwrite:
        raise FileExistsError(
            "Output exists; pass --overwrite to replace: {}".format(existing[0])
        )


def make_figure(experiment, theory, hmt_percent, log_likelihood, fit, output_path):
    plt.rcParams.update(
        {
            "font.family": "DejaVu Sans",
            "mathtext.fontset": "dejavusans",
            "axes.unicode_minus": False,
            "axes.linewidth": 1.1,
            "font.size": 12.5,
            "axes.labelsize": 15.5,
            "xtick.labelsize": 12.5,
            "ytick.labelsize": 12.5,
            "legend.fontsize": 11.8,
            "pdf.fonttype": 42,
            "ps.fonttype": 42,
        }
    )
    # The figure is inserted at full thesis text width.  A compact source
    # canvas prevents excessive down-scaling of text, markers, and line keys.
    figure, axes = plt.subplots(1, 2, figsize=(9.4, 4.2))

    spectrum_axis = axes[0]
    theory_handles = []
    for index, hmt_value in enumerate(HMT_DISPLAY_PERCENT):
        line, = spectrum_axis.plot(
            theory[:, 0],
            theory[:, index + 1],
            color=COLORS[index],
            linestyle=LINESTYLES[index],
            linewidth=2.2,
            label=r"${:.0f}\%$".format(hmt_value),
        )
        theory_handles.append(line)
    experiment_handle = spectrum_axis.errorbar(
        experiment[:, 0],
        experiment[:, 1],
        yerr=experiment[:, 2],
        fmt="o",
        color="black",
        markersize=5.8,
        elinewidth=1.5,
        capsize=3.0,
        capthick=1.2,
        label="Experiment",
        zorder=3,
    )
    spectrum_axis.set_yscale("log")
    spectrum_axis.set_xlim(0.0, 100.0)
    spectrum_axis.set_ylim(1.0, 3.0e4)
    spectrum_axis.set_xlabel(r"$E_{\gamma}^{\mathrm{c.m.}}$ (MeV)")
    spectrum_axis.set_ylabel("Counts")
    # Matplotlib fills multi-column legends by column.  This ordering displays
    # rows as Experiment/0%, 10%/20%, and 30%/40%.  The two-column box stays in
    # the reserved upper-right band without covering the low-energy data.
    spectrum_axis.legend(
        handles=[
            experiment_handle,
            theory_handles[1],
            theory_handles[3],
            theory_handles[0],
            theory_handles[2],
            theory_handles[4],
        ],
        labels=["Experiment", r"$10\%$", r"$30\%$", r"$0\%$", r"$20\%$", r"$40\%$"],
        title=r"$R_{\mathrm{HMT}}$",
        loc="upper right",
        bbox_to_anchor=(0.98, 0.97),
        frameon=False,
        ncol=2,
        columnspacing=0.6,
        handlelength=1.8,
        handletextpad=0.5,
        labelspacing=0.35,
        borderpad=0.35,
    )
    spectrum_axis.text(
        0.04,
        0.94,
        "(a)",
        transform=spectrum_axis.transAxes,
        ha="left",
        va="top",
        fontsize=16,
        fontweight="bold",
    )

    likelihood_axis = axes[1]
    relative_likelihood = log_likelihood - log_likelihood[0]
    likelihood_axis.plot(
        hmt_percent,
        relative_likelihood,
        "o",
        color="#1f5f99",
        markersize=7.0,
        label="Likelihood values",
        zorder=3,
    )
    coefficients = np.asarray(
        [
            fit["quadratic_coefficients"]["a"],
            fit["quadratic_coefficients"]["b"],
            fit["quadratic_coefficients"]["c"],
        ]
    )
    fit_x = np.linspace(0.0, 40.0, 401)
    fit_y = np.polyval(coefficients, fit_x) - log_likelihood[0]
    likelihood_axis.plot(
        fit_x,
        fit_y,
        color="#1f5f99",
        linestyle="--",
        linewidth=2.3,
        label="Quadratic fit",
        zorder=2,
    )
    maximum_relative = fit["maximum_log_likelihood"] - log_likelihood[0]
    likelihood_y_min = -2.0
    for interval in fit["intervals"]:
        level = maximum_relative - interval["drop_delta_log_likelihood"]
        lower = interval["lower_percent"]
        upper = interval["upper_percent"]
        likelihood_axis.hlines(
            level,
            lower,
            upper,
            colors="#4d4d4d",
            linestyles="--",
            linewidth=1.1,
            zorder=1,
        )
        likelihood_axis.vlines(
            (lower, upper),
            likelihood_y_min,
            level,
            colors="#4d4d4d",
            linestyles="--",
            linewidth=1.1,
            zorder=1,
        )
        likelihood_axis.text(
            upper + 0.5,
            level,
            r"${}\sigma$".format(interval["sigma_level"]),
            ha="left",
            va="center",
            fontsize=12.5,
        )
    likelihood_axis.set_xlim(-1.0, 43.0)
    # Reserve a narrow band above the likelihood maximum for the in-panel
    # legend, keeping it clear of both the fitted curve and the data points.
    likelihood_axis.set_ylim(likelihood_y_min, maximum_relative + 8.0)
    likelihood_axis.set_xticks(np.arange(0.0, 41.0, 5.0))
    likelihood_axis.set_xlabel(r"$R_{\mathrm{HMT}}$ (%)")
    likelihood_axis.set_ylabel(r"$\Delta_0\ell(R_{\mathrm{HMT}})$")
    likelihood_axis.legend(
        loc="upper center",
        bbox_to_anchor=(0.50, 0.96),
        frameon=False,
        ncol=2,
        fontsize=11.2,
        handlelength=1.8,
        handletextpad=0.5,
        columnspacing=0.8,
        borderpad=0.35,
    )
    likelihood_axis.text(
        0.04,
        0.79,
        "(b)",
        transform=likelihood_axis.transAxes,
        ha="left",
        va="top",
        fontsize=16,
        fontweight="bold",
    )

    for axis in axes:
        axis.tick_params(which="both", direction="in", top=True, right=True)
        axis.minorticks_on()
    figure.subplots_adjust(left=0.085, right=0.985, bottom=0.17, top=0.965, wspace=0.34)
    output_path.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(str(output_path))
    plt.close(figure)


def main():
    args = parse_arguments()
    experiment_path = args.experiment.resolve()
    theory_path = args.theory.resolve()
    output_path = args.output.resolve()
    metadata_path = args.metadata.resolve() if args.metadata is not None else None
    likelihood_path = (
        args.likelihood_root.resolve()
        if args.likelihood_root is not None
        else args.likelihood_table.resolve()
    )
    if output_path.suffix.lower() != ".pdf":
        raise ValueError("The primary output must be a PDF")
    ensure_writable((output_path, metadata_path), args.overwrite)

    experiment_raw = load_experiment(experiment_path)
    experiment = transform_experiment_errors(
        experiment_raw, args.statistical_error_divisor
    )
    theory = load_theory(theory_path)
    if args.likelihood_root is not None:
        hmt_percent, log_likelihood = load_likelihood_root(likelihood_path)
        likelihood_source = "treeSysErr:FLikeValue"
    else:
        hmt_percent, log_likelihood = load_likelihood_table(likelihood_path)
        likelihood_source = "two-column table"
    fit = fit_fast_likelihood(hmt_percent, log_likelihood)
    make_figure(
        experiment,
        theory,
        hmt_percent,
        log_likelihood,
        fit,
        output_path,
    )

    if metadata_path is not None:
        record = {
            "schema_version": 1,
            "inputs": {
                "experiment": {
                    "path": str(experiment_path),
                    "sha256": sha256(experiment_path),
                    "columns": [
                        "energy_cm_mev",
                        "counts_cm",
                        experiment_error_column_name(
                            args.statistical_error_divisor
                        ),
                    ],
                },
                "theory": {
                    "path": str(theory_path),
                    "sha256": sha256(theory_path),
                    "columns": [
                        "energy_cm_mev",
                        "hmt_0",
                        "hmt_10",
                        "hmt_20",
                        "hmt_30",
                        "hmt_40",
                    ],
                },
                "likelihood": {
                    "path": str(likelihood_path),
                    "sha256": sha256(likelihood_path),
                    "source": likelihood_source,
                },
            },
            "physics_contract": {
                "display_rebin_mev": 4.0,
                "likelihood_rebin_mev": 2.0,
                "likelihood_energy_range_cm_mev": [35.0, 100.0],
                "theory_display_scale": 1.7e9,
                "hmt_scan_percent": hmt_percent.tolist(),
                "quadratic_fit_range_percent": [5.0, 35.0],
                "quadratic_curve_display_range_percent": [0.0, 40.0],
                "relative_reference_percent": 0.0,
                "statistical_error_transform": {
                    "operation": "sigma_cm = sigma_input / divisor",
                    "divisor": args.statistical_error_divisor,
                },
            },
            "log_likelihood": log_likelihood.tolist(),
            "relative_log_likelihood": (
                log_likelihood - log_likelihood[0]
            ).tolist(),
            "fit": fit,
            "publication_rounding": {
                "best_fit_percent": round(fit["vertex_percent"], 1),
                "one_sigma_half_width_percent": round(
                    fit["intervals"][0]["half_width_percent"], 1
                ),
            },
            "output": {
                "path": str(output_path),
                "sha256": sha256(output_path),
            },
            "software": {
                "python": sys.version.split()[0],
                "numpy": np.__version__,
                "matplotlib": matplotlib.__version__,
            },
        }
        metadata_path.parent.mkdir(parents=True, exist_ok=True)
        metadata_path.write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")

    print("Saved {}".format(output_path))
    print(
        "Fast-background HMT = {:.10f}% ; 1 sigma half-width = {:.10f}%".format(
            fit["vertex_percent"], fit["intervals"][0]["half_width_percent"]
        )
    )
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception as error:
        print("ERROR: {}".format(error), file=sys.stderr)
        sys.exit(1)
