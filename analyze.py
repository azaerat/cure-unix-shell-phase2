"""Descriptive stats + graphs. Usage: python3 analyze.py   (needs pandas, matplotlib)"""
import pandas as pd, matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

def summarize(csv, group, out, title, xlabel, png):
    df = pd.read_csv(csv)
    g = df.groupby(["method", group])["seconds"]
    s = g.agg(["count", "mean", "median", "std", "min", "max"]).reset_index()
    s.to_csv(out, index=False)
    print(f"\n== {title} ==\n", s.round(6).to_string(index=False))
    fig, ax = plt.subplots(figsize=(8, 5))
    for meth, d in s.groupby("method"):
        ax.errorbar(d[group], d["mean"], yerr=d["std"], marker="o", capsize=3, label=meth)
    ax.set_xscale("log"); ax.set_yscale("log")
    ax.set_xlabel(xlabel); ax.set_ylabel("Time (s), mean ± std dev")
    ax.set_title(title); ax.legend(); ax.grid(True, which="both", alpha=.3)
    fig.tight_layout(); fig.savefig(png, dpi=150)

summarize("io_results.csv", "size_mb", "io_summary.csv",
          "File copy time by method", "File size (MB)", "io_plot.png")
summarize("proc_results.csv", "parent_mb", "proc_summary.csv",
          "Process creation time by parent memory", "Parent memory footprint (MB)", "proc_plot.png")
