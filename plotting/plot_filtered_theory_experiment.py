#!/usr/bin/env python3
"""Plot response-folded HMT predictions with the experimental gamma spectrum.

This is a standalone migration of the final plotting cell in the historical
SystemError/TheoreticalExpDraw.ipynb. It consumes already prepared text tables
and deliberately performs no rebinning, normalization, response folding, or
uncertainty calculation.
"""

import argparse
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


HMT_VALUES = (0, 10, 20, 30, 40)
COLORS = ("#024163", "#066190", "#000000", "#D98380", "#8E0F31")
LINESTYLES = ("--", "--", "-", "-.", "-.")


def parse_arguments():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--experiment",
        required=True,
        type=Path,
        help="Four-column ExpDATA.txt table.",
    )
    parser.add_argument(
        "--theory",
        required=True,
        type=Path,
        help="Six-column BUUDATA.txt table.",
    )
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument(
        "--png",
        type=Path,
        help="Optional 300-dpi PNG preview; the PDF remains the primary output.",
    )
    return parser.parse_args()


def load_table(path, expected_columns, description):
    if not path.is_file():
        raise FileNotFoundError("{} not found: {}".format(description, path))
    table = np.loadtxt(str(path), ndmin=2)
    if table.shape[1] != expected_columns:
        raise ValueError(
            "{} must contain exactly {} columns; found {} in {}".format(
                description, expected_columns, table.shape[1], path
            )
        )
    if table.shape[0] < 2:
        raise ValueError("{} contains fewer than two rows: {}".format(description, path))
    if not np.all(np.isfinite(table)):
        raise ValueError("{} contains non-finite values: {}".format(description, path))
    if np.any(np.diff(table[:, 0]) <= 0.0):
        raise ValueError("Energy values are not strictly increasing in {}".format(path))
    return table


def load_experiment(path):
    table = load_table(path, 4, "experimental-spectrum table")
    if np.any(table[:, 2:] < 0.0):
        raise ValueError("Experimental uncertainties must be non-negative: {}".format(path))
    return table


def load_theory(path):
    table = load_table(path, 6, "folded-theory table")
    if np.any(table[:, 1:] < 0.0):
        raise ValueError("Folded theory values must be non-negative: {}".format(path))
    return table


def main():
    args = parse_arguments()
    experiment = load_experiment(args.experiment)
    theory = load_theory(args.theory)

    plt.rcParams.update(
        {
            "font.family": "DejaVu Sans",
            "axes.unicode_minus": False,
        }
    )

    figure, axis = plt.subplots(figsize=(8, 6))
    theory_handles = []
    theory_labels = []
    for index, hmt_percent in enumerate(HMT_VALUES):
        line, = axis.plot(
            theory[:, 0],
            theory[:, index + 1],
            color=COLORS[index],
            linestyle=LINESTYLES[index],
            linewidth=2,
            label=r"${}\%$".format(hmt_percent),
        )
        theory_handles.append(line)
        theory_labels.append(r"${}\%$".format(hmt_percent))

    experimental_handle = axis.errorbar(
        experiment[:, 0],
        experiment[:, 1],
        yerr=experiment[:, 2],
        fmt="o",
        color="#000000",
        label="Experiment",
        markersize=6,
        elinewidth=2,
        capsize=4,
    )
    systematic_handle = axis.fill_between(
        experiment[:, 0],
        experiment[:, 1] - experiment[:, 3],
        experiment[:, 1] + experiment[:, 3],
        color="#000000",
        alpha=0.4,
        label="Systematic Errors",
    )

    theory_legend = axis.legend(
        handles=theory_handles,
        labels=theory_labels,
        loc="upper right",
        bbox_to_anchor=(1, 0.9),
        fontsize=18,
        frameon=False,
    )
    axis.add_artist(theory_legend)
    data_legend = axis.legend(
        handles=[experimental_handle, systematic_handle],
        labels=["Experiment", "Systematic Errors"],
        loc="lower right",
        bbox_to_anchor=(0.6, -0.01),
        fontsize=18,
        frameon=False,
    )
    axis.add_artist(data_legend)

    axis.set_yscale("log")
    axis.set_xlabel(r"$E_{\gamma}^{\mathrm{c.m.}}$ [MeV]", fontsize=30)
    axis.set_ylabel("Counts", fontsize=30)
    axis.set_xlim(0, 100)
    axis.set_ylim(2, 1.0e5)
    axis.text(86, 4.0e4, r"$R_{\mathrm{HMT}}$", fontsize=20)
    axis.tick_params(axis="both", which="major", labelsize=25)
    figure.tight_layout()

    args.output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(args.output, dpi=300)
    if args.png is not None:
        args.png.parent.mkdir(parents=True, exist_ok=True)
        figure.savefig(args.png, dpi=300)
    plt.close(figure)

    print("Saved {}".format(args.output.resolve()))
    print("No rebinning, normalization, folding, or uncertainty calculation was applied.")


if __name__ == "__main__":
    main()
