#!/usr/bin/env python3
# ============================================================================
#  Virtual Memory and Page Replacement Simulator   (OS Lab Project - B1)
#  Team: Abubakar (067), Arham (079), Ghazanfar (056)
#
#  scripts/plot_results.py
#  Draws graphs from the CSV files written by "./vmsim experiments".
#  (Python is used ONLY for visualization, as allowed by the guidelines.)
#
#  Usage:  python3 scripts/plot_results.py results
#  Needs:  sudo apt install python3-matplotlib
# ============================================================================
import csv
import os
import sys

import matplotlib
matplotlib.use("Agg")                      # no display needed
import matplotlib.pyplot as plt

DIR = sys.argv[1] if len(sys.argv) > 1 else "results"

COLORS = {"FIFO": "#2a78b5", "LRU": "#e07b39", "OPT": "#3a9a5b",
          "CLOCK": "#8c5fb8", "LFU": "#c9473f"}
MARKERS = {"FIFO": "o", "LRU": "s", "OPT": "^", "CLOCK": "D", "LFU": "v"}

plt.rcParams.update({"font.size": 10, "axes.spines.top": False,
                     "axes.spines.right": False, "axes.grid": True,
                     "grid.alpha": 0.3, "figure.dpi": 150})


def read(name):
    with open(os.path.join(DIR, name), newline="") as f:
        rows = list(csv.DictReader(f))
    return rows


def faults_vs_frames(csv_name, png_name, title):
    rows = read(csv_name)
    frames = [int(r["frames"]) for r in rows]
    fig, ax = plt.subplots(figsize=(7, 4.2))
    for alg in [k for k in rows[0].keys() if k != "frames"]:
        ax.plot(frames, [int(r[alg]) for r in rows], marker=MARKERS.get(alg, "o"),
                markersize=4, linewidth=1.8, color=COLORS.get(alg), label=alg)
    ax.set_xlabel("Number of frames")
    ax.set_ylabel("Page faults")
    ax.set_title(title)
    ax.set_xticks(frames if len(frames) <= 20 else frames[::2])
    ax.legend(frameon=False)
    fig.tight_layout()
    fig.savefig(os.path.join(DIR, png_name))
    plt.close(fig)
    print("  wrote", os.path.join(DIR, png_name))


def belady():
    rows = read("exp5_belady.csv")
    frames = [int(r["frames"]) for r in rows]
    fig, ax = plt.subplots(figsize=(7, 4.2))
    for alg in ["FIFO", "LRU", "OPT"]:
        ax.plot(frames, [int(r[alg]) for r in rows], marker=MARKERS[alg],
                linewidth=1.8, color=COLORS[alg], label=alg)
    fifo = {int(r["frames"]): int(r["FIFO"]) for r in rows}
    ax.annotate("FIFO: 4 frames give MORE faults\nthan 3 frames (9 -> 10)",
                xy=(4, fifo[4]), xytext=(4.6, fifo[4] + 1.2),
                arrowprops=dict(arrowstyle="->", color="#444"), fontsize=9)
    ax.set_xlabel("Number of frames")
    ax.set_ylabel("Page faults")
    ax.set_title("Belady's anomaly  (1 2 3 4 1 2 5 1 2 3 4 5)")
    ax.set_xticks(frames)
    ax.legend(frameon=False)
    fig.tight_layout()
    fig.savefig(os.path.join(DIR, "exp5_belady.png"))
    plt.close(fig)
    print("  wrote", os.path.join(DIR, "exp5_belady.png"))


def tlb():
    rows = read("exp6_tlb.csv")
    size = [int(r["tlb_size"]) for r in rows]
    hit = [float(r["tlb_hit_rate"]) * 100 for r in rows]
    fig, ax = plt.subplots(figsize=(7, 4.2))
    ax.plot(range(len(size)), hit, marker="o", color="#2a78b5", linewidth=1.8)
    for i, h in enumerate(hit):
        ax.annotate(f"{h:.1f}%", (i, h), textcoords="offset points",
                    xytext=(0, 7), ha="center", fontsize=8)
    ax.set_xticks(range(len(size)), [str(s) for s in size])
    ax.set_xlabel("TLB entries")
    ax.set_ylabel("TLB hit rate (%)")
    ax.set_ylim(0, 105)
    ax.set_title("TLB size vs hit rate (5000 addresses, 32 frames, LRU)")
    fig.tight_layout()
    fig.savefig(os.path.join(DIR, "exp6_tlb.png"))
    plt.close(fig)
    print("  wrote", os.path.join(DIR, "exp6_tlb.png"))


def summary_bars():
    # total faults over all frame counts, one group per workload
    files = [("exp2_uniform.csv", "Uniform"), ("exp3_locality.csv", "Locality"),
             ("exp4_loop.csv", "Loop")]
    algs = ["FIFO", "LRU", "OPT", "CLOCK", "LFU"]
    fig, ax = plt.subplots(figsize=(7.5, 4.2))
    width = 0.16
    for k, alg in enumerate(algs):
        vals = []
        for f, _ in files:
            rows = [r for r in read(f) if 4 <= int(r["frames"]) <= 16]
            vals.append(sum(int(r[alg]) for r in rows) / len(rows))
        xs = [i + (k - 2) * width for i in range(len(files))]
        ax.bar(xs, vals, width, color=COLORS[alg], label=alg)
    ax.set_xticks(range(len(files)), [n for _, n in files])
    ax.set_ylabel("Average page faults (4-16 frames)")
    ax.set_title("Average page faults by workload (1000 references, 20 pages)")
    ax.legend(frameon=False, ncol=5, loc="upper center", bbox_to_anchor=(0.5, -0.1))
    fig.tight_layout()
    fig.savefig(os.path.join(DIR, "summary_bars.png"))
    plt.close(fig)
    print("  wrote", os.path.join(DIR, "summary_bars.png"))


if __name__ == "__main__":
    faults_vs_frames("exp1_textbook.csv", "exp1_textbook.png",
                     "Textbook string (Silberschatz): page faults vs frames")
    faults_vs_frames("exp2_uniform.csv", "exp2_uniform.png",
                     "Uniform random workload: page faults vs frames")
    faults_vs_frames("exp3_locality.csv", "exp3_locality.png",
                     "Workload with locality of reference: page faults vs frames")
    faults_vs_frames("exp4_loop.csv", "exp4_loop.png",
                     "Looping workload (0..19 repeated): page faults vs frames")
    belady()
    tlb()
    summary_bars()
