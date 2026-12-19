import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv("res.csv")

# время выполнения на одном процессе
seq = df[df["procs"] == 1][["mode", "rows", "cols", "time"]]
seq = seq.rename(columns={"time": "T1"})

df = df.merge(seq, on=["mode", "rows", "cols"], how="left")

# ускорение и эффективность
df["speedup"] = df["T1"] / df["time"]
df["efficiency"] = df["speedup"] / df["procs"]

sizes = [(5, 5), (23, 48), (126, 38), (100, 100), (1500, 1300)]

methods = {
    "rows": ("По строкам", "tab:blue"),
    "cols": ("По столбцам", "tab:orange"),
    "blocks": ("По блокам", "tab:green")
}

num_processes = [1, 2, 3, 4, 5, 6]

def build_graph(metric, ylabel, title, filename):
    fig, axes = plt.subplots(2, 3, figsize=(15, 9))
    axes = axes.flatten()

    for i, (rows, cols) in enumerate(sizes):
        ax = axes[i]
        for mode, (label, color) in methods.items():
            sub = df[(df["rows"] == rows) & (df["cols"] == cols) & (df["mode"] == mode)].sort_values("procs")
            ax.plot(sub["procs"], sub[metric], "o-", color=color, linewidth=2, markersize=6, label=label)

        if metric == "time":
            ax.set_yscale("log")

        if metric == "speedup":
            ax.plot(num_processes, num_processes, "k--", label="Идеал S = p")

        if metric == "efficiency":
            ax.axhline(1.0, color="black", linestyle="--", label="Идеал E = 1")

        ax.set_title(f"Матрица {rows} × {cols}")
        ax.set_xlabel("Число процессов p")
        ax.set_ylabel(ylabel)
        ax.set_xticks(num_processes)
        ax.grid(True, which="both", alpha=0.3)

    handles, labels = axes[0].get_legend_handles_labels()
    axes[5].axis("off")
    axes[5].legend(handles, labels, loc="center")
    fig.suptitle(title, fontsize=16)
    plt.tight_layout()
    plt.savefig(filename, dpi=150)
    plt.close(fig)

build_graph("time", "Время T, с", "Время выполнения MPI", "time_mpi.png") # время выполнения
build_graph("speedup", "Ускорение S = T₁ / Tₚ", "Ускорение MPI", "speedup_mpi.png") # ускорение
build_graph("efficiency", "Эффективность E = S / p", "Эффективность MPI", "efficiency_mpi.png") # эффективность