#!/usr/bin/env python3
"""
Plot sunrise and sunset times from a CSV file.

CSV format: day_of_year, sunrise_decimal_hours, sunset_decimal_hours
Example:    1, 8.52, 15.73
"""

import sys
import csv
import math
import argparse
from pathlib import Path

# ── optional imports ──────────────────────────────────────────────────────────
try:
    import matplotlib.pyplot as plt
    import matplotlib.ticker as ticker
    import matplotlib.patches as mpatches
    from matplotlib.collections import PolyCollection
    import numpy as np
except ImportError:
    sys.exit("Please install matplotlib and numpy:  pip install matplotlib numpy")

# ── helpers ───────────────────────────────────────────────────────────────────

MONTH_STARTS = [1, 32, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335]
MONTH_NAMES  = ["Jan","Feb","Mar","Apr","May","Jun",
                "Jul","Aug","Sep","Oct","Nov","Dec"]

def decimal_to_hhmm(dec: float) -> str:
    """Convert decimal hours (e.g. 6.5) to 'HH:MM'."""
    h = int(dec)
    m = round((dec - h) * 60)
    if m == 60:
        h += 1; m = 0
    return f"{h:02d}:{m:02d}"

def daylight_hours(sunrise, sunset):
    return sunset - sunrise

def load_csv(path: str):
    days, sunrises, sunsets = [], [], []
    with open(path, newline="") as f:
        # skip header if present
        sample = f.read(512); f.seek(0)
        has_header = not sample.lstrip()[0].isdigit()
        reader = csv.reader(f)
        if has_header:
            next(reader)
        for row in reader:
            if len(row) < 3:
                continue
            days.append(float(row[0]))
            sunrises.append(float(row[1]))
            sunsets.append(float(row[2]))
    return days, sunrises, sunsets

# ── main plot ─────────────────────────────────────────────────────────────────

def plot(days, sunrises, sunsets, title="Sunrise & Sunset"):
    days      = np.array(days)
    sunrises  = np.array(sunrises)
    sunsets   = np.array(sunsets)
    daylight  = sunsets - sunrises
    midnight  = np.zeros_like(days)
    full_day  = np.full_like(days, 24.0)

    fig, axes = plt.subplots(
        2, 1,
        figsize=(13, 8),
        gridspec_kw={"height_ratios": [3, 1], "hspace": 0.08},
        facecolor="#0d1117",
    )

    # ── top panel: the sky chart ───────────────────────────────────────────────
    ax = axes[0]
    ax.set_facecolor("#0d1117")

    # night bands (top & bottom)
    ax.fill_between(days, midnight, sunrises,  color="#0a1628", zorder=1)
    ax.fill_between(days, sunsets,  full_day,  color="#0a1628", zorder=1)

    # day band
    verts = list(zip(
        np.concatenate([days, days[::-1]]),
        np.concatenate([sunsets, sunrises[::-1]])
    ))
    poly = mpatches.Polygon(verts, closed=True,
                            facecolor="#FFD580", alpha=0.18, zorder=2)
    ax.add_patch(poly)

    # golden-hour glow
    for offset, alpha in [(0.5, 0.10), (0.25, 0.14)]:
        ax.fill_between(days, sunrises, sunrises + offset,
                        color="#FF8C00", alpha=alpha, zorder=3)
        ax.fill_between(days, sunsets - offset, sunsets,
                        color="#FF4500", alpha=alpha, zorder=3)

    # sunrise / sunset lines
    ax.plot(days, sunrises, color="#FFB347", lw=1.8, zorder=5, label="Sunrise")
    ax.plot(days, sunsets,  color="#FF6B35", lw=1.8, zorder=5, label="Sunset")

    # noon reference
    ax.axhline(12, color="#ffffff", lw=0.5, ls="--", alpha=0.15, zorder=4)
    ax.text(days[-1] + 1, 12, "noon", color="#ffffff", alpha=0.3,
            va="center", fontsize=7)

    # y-axis: hours
    ax.yaxis.set_major_locator(ticker.MultipleLocator(2))
    ax.yaxis.set_major_formatter(ticker.FuncFormatter(
        lambda v, _: decimal_to_hhmm(v) if 0 <= v <= 24 else ""))
    ax.set_ylim(0, 24)
    ax.tick_params(axis="y", colors="#aaaaaa", labelsize=8)
    ax.set_ylabel("Time of day", color="#aaaaaa", fontsize=9, labelpad=8)

    # x-axis: month labels
    ax.set_xlim(days[0], days[-1])
    ax.set_xticks([])          # hide numeric ticks on top panel
    for ms, mn in zip(MONTH_STARTS, MONTH_NAMES):
        if ms >= days[0] and ms <= days[-1]:
            ax.axvline(ms, color="#ffffff", lw=0.4, alpha=0.12, zorder=1)

    ax.spines[:].set_visible(False)
    ax.tick_params(axis="x", bottom=False)

    legend = ax.legend(loc="upper left", framealpha=0, labelcolor="white",
                       fontsize=9, handlelength=1.5)

    ax.set_title(title, color="#eeeeee", fontsize=14, fontweight="bold",
                 pad=12, loc="left")

    # ── bottom panel: daylight hours ──────────────────────────────────────────
    ax2 = axes[1]
    ax2.set_facecolor("#0d1117")

    ax2.fill_between(days, daylight, alpha=0.25, color="#FFD580", zorder=2)
    ax2.plot(days, daylight, color="#FFD580", lw=1.8, zorder=3)

    # peak & trough annotations
    peak_day   = days[np.argmax(daylight)]
    trough_day = days[np.argmin(daylight)]
    peak_val   = daylight.max()
    trough_val = daylight.min()

    for xd, yv, sym, col in [
        (peak_day,   peak_val,   "▲", "#FFD580"),
        (trough_day, trough_val, "▼", "#6699cc"),
    ]:
        ax2.annotate(
            f"{sym} {decimal_to_hhmm(yv)}",
            xy=(xd, yv), xytext=(0, 8 if sym == "▲" else -14),
            textcoords="offset points", ha="center",
            color=col, fontsize=7.5, fontweight="bold",
        )

    ax2.set_xlim(days[0], days[-1])
    ax2.set_ylim(max(0, trough_val - 1), peak_val + 1)

    # month labels on bottom panel
    month_ticks   = [ms for ms in MONTH_STARTS if days[0] <= ms <= days[-1]]
    month_lbls    = [MONTH_NAMES[MONTH_STARTS.index(ms)] for ms in month_ticks]
    ax2.set_xticks(month_ticks)
    ax2.set_xticklabels(month_lbls, color="#aaaaaa", fontsize=8)
    ax2.xaxis.set_tick_params(length=0)

    ax2.yaxis.set_major_locator(ticker.MultipleLocator(2))
    ax2.yaxis.set_major_formatter(ticker.FuncFormatter(
        lambda v, _: f"{v:.0f}h" if v >= 0 else ""))
    ax2.tick_params(axis="y", colors="#aaaaaa", labelsize=8)
    ax2.set_ylabel("Daylight", color="#aaaaaa", fontsize=9, labelpad=8)

    for ms in month_ticks:
        ax2.axvline(ms, color="#ffffff", lw=0.4, alpha=0.12, zorder=1)

    ax2.spines[:].set_visible(False)

    fig.tight_layout(pad=0.5)
    return fig

# ── entry point ───────────────────────────────────────────────────────────────

def main():
    parser = argparse.ArgumentParser(
        description="Plot sunrise/sunset data from a CSV file.")
    parser.add_argument("csv_file", help="Path to the CSV file")
    parser.add_argument("-t", "--title", default="Sunrise & Sunset",
                        help="Chart title (default: 'Sunrise & Sunset')")
    parser.add_argument("-o", "--output",
                        help="Save to file instead of showing interactively "
                             "(e.g. chart.png, chart.pdf)")
    args = parser.parse_args()

    path = Path(args.csv_file)
    if not path.exists():
        sys.exit(f"File not found: {path}")

    days, sunrises, sunsets = load_csv(str(path))
    if not days:
        sys.exit("No data rows found in the CSV.")

    print(f"Loaded {len(days)} data points  "
          f"(day {int(days[0])} → {int(days[-1])})")

    fig = plot(days, sunrises, sunsets, title=args.title)

    if args.output:
        fig.savefig(args.output, dpi=150, bbox_inches="tight",
                    facecolor=fig.get_facecolor())
        print(f"Saved to {args.output}")
    else:
        plt.show()

if __name__ == "__main__":
    main()
