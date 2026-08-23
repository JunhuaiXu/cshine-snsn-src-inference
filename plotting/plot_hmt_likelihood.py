#!/usr/bin/env python3
"""Plot the published HMT likelihood points and frozen quadratic fit.

This is the standalone migration of the final likelihood-only plotting cell in
``SystemError/FigDraw.ipynb``.  It reads the two-column ``flikeDATA.txt``
product of the nine-spectrum likelihood stage and uses the same fitting helper
as the numerical fit entry, so the plotted curve and reported intervals cannot
silently diverge.
"""

import argparse
import json
from pathlib import Path
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


REPRODUCIBLE_ROOT = Path(__file__).resolve().parents[1]
if str(REPRODUCIBLE_ROOT) not in sys.path:
    sys.path.insert(0, str(REPRODUCIBLE_ROOT))

from analysis.hmt_inference.fit_hmt_likelihood import (  # noqa: E402
    HMT_PERCENT,
    fit_likelihood_table,
    read_likelihood_table,
    sha256,
)


def parse_arguments():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--input",
        required=True,
        type=Path,
        help="Two-column flikeDATA.txt likelihood table.",
    )
    parser.add_argument("--output", required=True, type=Path, help="Output PDF.")
    parser.add_argument(
        "--metadata",
        type=Path,
        help="Optional JSON record of the input, fit, and generated figure.",
    )
    parser.add_argument(
        "--overwrite",
        action="store_true",
        help="Replace an existing PDF or metadata record.",
    )
    return parser.parse_args()


def ensure_writable(paths, overwrite):
    existing = [path for path in paths if path is not None and path.exists()]
    if existing and not overwrite:
        raise FileExistsError(
            "Output exists; pass --overwrite to replace: {}".format(existing[0])
        )


def main():
    args = parse_arguments()
    input_path = args.input.resolve()
    output_path = args.output.resolve()
    metadata_path = args.metadata.resolve() if args.metadata is not None else None

    if not input_path.is_file():
        raise FileNotFoundError("Missing likelihood table: {}".format(input_path))
    if output_path.suffix.lower() != ".pdf":
        raise ValueError("The primary figure output must be a PDF")
    ensure_writable((output_path, metadata_path), args.overwrite)

    likelihood, systematic_uncertainty = read_likelihood_table(input_path)
    fit = fit_likelihood_table(likelihood, systematic_uncertainty)
    coefficients = np.asarray(
        [
            fit["quadratic_coefficients"]["a"],
            fit["quadratic_coefficients"]["b"],
            fit["quadratic_coefficients"]["c"],
        ],
        dtype=float,
    )

    plt.rcParams.update(
        {
            "font.family": "DejaVu Sans",
            "mathtext.fontset": "dejavusans",
            "axes.unicode_minus": False,
            "axes.linewidth": 1.1,
            "font.size": 13.5,
            "axes.labelsize": 17,
            "xtick.labelsize": 13.5,
            "ytick.labelsize": 13.5,
            "legend.fontsize": 13.5,
            "pdf.fonttype": 42,
            "ps.fonttype": 42,
        }
    )

    # Keep the source canvas close to its final thesis size so that labels,
    # markers, and line samples remain legible after LaTeX scaling.
    figure, axis = plt.subplots(figsize=(7.2, 5.2))
    color = "#1f5f99"
    likelihood_handle = axis.errorbar(
        HMT_PERCENT,
        likelihood,
        yerr=systematic_uncertainty,
        fmt="o",
        color=color,
        markersize=8.0,
        elinewidth=1.8,
        capsize=4.0,
        capthick=1.4,
        label="Likelihood values",
        zorder=3,
    )

    fit_x = np.linspace(float(HMT_PERCENT[0]), float(HMT_PERCENT[-1]), 401)
    fit_handle, = axis.plot(
        fit_x,
        np.polyval(coefficients, fit_x),
        color=color,
        linestyle="--",
        linewidth=2.4,
        label="Quadratic fit",
        zorder=2,
    )

    for interval in fit["intervals"]:
        lower = interval["lower_percent"]
        upper = interval["upper_percent"]
        level = (
            fit["maximum_delta_log_likelihood"]
            - interval["drop_delta_log_likelihood"]
        )
        axis.hlines(
            level,
            lower,
            upper,
            colors="#4d4d4d",
            linestyles="--",
            linewidth=1.1,
            zorder=1,
        )
        axis.vlines(
            (lower, upper),
            0.0,
            level,
            colors="#4d4d4d",
            linestyles="--",
            linewidth=1.1,
            zorder=1,
        )
        axis.text(
            upper + 0.55,
            level,
            r"${}\sigma$".format(interval["sigma_level"]),
            ha="left",
            va="center",
            fontsize=13.0,
        )

    axis.set_xlabel(r"$R_{\mathrm{HMT}}$ (%)")
    axis.set_ylabel(r"$\Delta_0\ell(R_{\mathrm{HMT}})$")
    axis.set_xlim(-1.0, 43.0)
    axis.set_ylim(0.0, 62.0)
    axis.set_xticks(np.arange(0.0, 41.0, 5.0))
    axis.tick_params(which="both", direction="in", top=True, right=True)
    axis.minorticks_on()
    axis.legend(
        handles=[likelihood_handle, fit_handle],
        labels=["Likelihood values", "Quadratic fit"],
        loc="lower center",
        frameon=True,
        framealpha=0.94,
        facecolor="white",
        edgecolor="none",
        ncol=2,
        handlelength=2.3,
        columnspacing=1.4,
    )
    figure.tight_layout()

    output_path.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(str(output_path))
    plt.close(figure)

    if metadata_path is not None:
        record = {
            "schema_version": 1,
            "input": {
                "path": str(input_path),
                "sha256": sha256(input_path),
                "rows": 9,
                "columns": [
                    "delta_log_likelihood",
                    "systematic_standard_deviation",
                ],
            },
            "physics_contract": {
                "hmt_percent": HMT_PERCENT.tolist(),
                "fit_range_percent": [5.0, 35.0],
                "fit_weight": "1 / systematic_standard_deviation",
                "likelihood_drops": [0.5, 4.5, 12.5],
            },
            "fit": fit,
            "output": {
                "path": str(output_path),
                "sha256": sha256(output_path),
                "format": "PDF",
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
        "Best-fit HMT = {:.10f}% ; 1 sigma half-width = {:.10f}%".format(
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
