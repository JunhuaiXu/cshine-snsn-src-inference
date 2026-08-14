#!/usr/bin/env python3
"""Plot the IBUU model-input-sensitivity spectra from prepared text tables.

The program intentionally performs no normalization. It preserves the curve
values supplied in the three historical Parameter_*.txt inputs.
"""

import argparse
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np


def parse_arguments():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--impact", required=True, type=Path)
    parser.add_argument("--mean-field", required=True, type=Path)
    parser.add_argument("--symmetry", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument(
        "--png",
        type=Path,
        help="Optional 300-dpi PNG preview; the PDF remains the primary output.",
    )
    return parser.parse_args()


def load_table(path, expected_columns, description):
    if not path.is_file():
        raise FileNotFoundError("{} table not found: {}".format(description, path))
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
    for column in range(0, expected_columns, 2):
        if np.any(np.diff(table[:, column]) <= 0.0):
            raise ValueError(
                "Energy column {} is not strictly increasing in {}".format(
                    column + 1, path
                )
            )
    if np.any(table[:, 1::2] < 0.0):
        raise ValueError(
            "Probability values must not be negative in {}".format(
                path
            )
        )
    if not np.any(table[:, 1::2] > 0.0):
        raise ValueError("No positive probability values were found in {}".format(path))
    return table


def plot_pairs(axis, table, labels, colors):
    for index, label in enumerate(labels):
        axis.plot(
            table[:, 2 * index],
            table[:, 2 * index + 1],
            color=colors[index],
            linewidth=2.0,
            label=label,
        )


def main():
    args = parse_arguments()
    impact = load_table(args.impact, 10, "impact-parameter")
    mean_field = load_table(args.mean_field, 10, "mean-field")
    symmetry = load_table(args.symmetry, 6, "symmetry-energy")

    plt.rcParams.update(
        {
            "font.family": "DejaVu Sans",
            "axes.unicode_minus": False,
            "font.size": 14,
            "axes.labelsize": 17,
            "xtick.labelsize": 14,
            "ytick.labelsize": 14,
            "legend.fontsize": 12,
            "axes.linewidth": 1.2,
            "pdf.fonttype": 42,
            "ps.fonttype": 42,
        }
    )

    colors = ["#4477AA", "#EE6677", "#228833", "#CCBB44", "#AA3377"]
    figure, axes = plt.subplots(
        nrows=1,
        ncols=3,
        figsize=(16, 4.8),
        sharex=True,
        sharey=True,
    )

    plot_pairs(
        axes[0],
        impact,
        [
            r"$b=0$--$5\ \mathrm{fm}$",
            r"$b=0\ \mathrm{fm}$",
            r"$b=5\ \mathrm{fm}$",
            r"$b=9\ \mathrm{fm}$",
            r"$b=0$--$9\ \mathrm{fm}$",
        ],
        colors,
    )
    plot_pairs(
        axes[1],
        mean_field,
        [
            "MDI",
            r"SBKD: $\sigma=7/6$",
            r"SBKD: $\sigma=4/3$",
            r"SBKD: $\sigma=2$",
            r"SBKD: $\sigma=2.77$",
        ],
        colors,
    )
    plot_pairs(
        axes[2],
        symmetry,
        [r"$x=-1$", r"$x=0$", r"$x=1$"],
        colors,
    )

    for axis, panel_label in zip(axes, ["(a)", "(b)", "(c)"]):
        axis.set_yscale("log")
        axis.set_xlabel(r"$E_\gamma\ (\mathrm{MeV})$")
        axis.minorticks_on()
        axis.tick_params(
            which="major",
            direction="in",
            top=True,
            right=True,
            length=6,
            width=1.1,
        )
        axis.tick_params(
            which="minor",
            direction="in",
            top=True,
            right=True,
            length=3,
            width=0.8,
        )
        axis.text(
            0.04,
            0.06,
            panel_label,
            transform=axis.transAxes,
            fontsize=17,
            fontweight="bold",
            ha="left",
            va="bottom",
        )
        axis.legend(
            loc="best",
            frameon=False,
            handlelength=2.4,
            borderaxespad=0.6,
        )

    axes[0].set_ylabel(
        r"$\mathrm{d}^{2}P/\mathrm{d}E_{\gamma}\mathrm{d}\Omega"
        r"\ (\mathrm{MeV}^{-1}\,\mathrm{sr}^{-1})$"
    )

    figure.subplots_adjust(
        left=0.085,
        right=0.99,
        bottom=0.17,
        top=0.97,
        wspace=0.08,
    )
    args.output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(args.output, bbox_inches="tight")
    if args.png is not None:
        args.png.parent.mkdir(parents=True, exist_ok=True)
        figure.savefig(args.png, dpi=300, bbox_inches="tight")
    plt.close(figure)

    print("Saved {}".format(args.output.resolve()))
    print("No curve normalization was applied by this script.")


if __name__ == "__main__":
    main()
