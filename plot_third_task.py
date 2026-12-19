import pandas as pd
import numpy as np
import matplotlib.pyplot as plt

df = pd.read_csv("exp_results_third.csv", header=None, names=["n", "procs", "time"])

seq = df[df.procs == 1].set_index("n")["time"]
df["speedup"] = df["n"].map(seq) / df["time"]
df["efficiency"] = df["speedup"] / df["procs"]

n_values = sorted(df.n.unique())
colors = plt.cm.viridis(np.linspace(0, 1, len(n_values)))

# dремя выполнения
plt.figure(figsize=(8, 5))
for n, c in zip(n_values, colors):
    sub = df[df.n == n].sort_values("procs")
    plt.plot(sub.procs, sub.time, "o-", color=c, label=f"n={n}")
plt.xticks([1, 2, 3, 4, 5, 6])
plt.yscale("log")
plt.xlabel("Число процессов p")
plt.ylabel("Время T, с")
plt.title("Время выполнения (MPI)")
plt.grid(True, which="both", alpha=0.3)
plt.legend()
plt.tight_layout()
plt.savefig("time_mpi.png", dpi=150)

# ускорение относительно одного процесса
fig, axes = plt.subplots(2, 3, figsize=(15, 9), sharey=True)
axes = axes.flatten()

for i, n in enumerate(n_values):
    ax = axes[i]
    sub = df[df.n == n].sort_values("procs")
    
    ax.plot(sub.procs, sub.speedup, "o-", color="tab:blue", markersize=8, linewidth=2, label="MPI версия")
    ax.axhline(1.0, color="tab:red", linestyle="--", linewidth=1.5, label="Последовательная (S=1)")
    
    ax.set_ylim(0, max(6, df.speedup.max() + 1))
    ax.set_xticks([1, 2, 3, 4, 5, 6])
    ax.set_title(f"n = {n}", fontsize=12)
    ax.grid(True, which="major", alpha=0.5)
    ax.set_xlabel("Число процессов p")
    
    if i == 0:
        ax.set_ylabel("Ускорение S = T₁/Tₚ")
        ax.legend(loc="upper left", framealpha=0.9)

for j in range(len(n_values), 6):
    axes[j].set_visible(False)

plt.tight_layout()
plt.savefig("speedup_mpi.png", dpi=150)

# эффективность
plt.figure(figsize=(8, 5))
for n, c in zip(n_values, colors):
    sub = df[df.n == n].sort_values("procs")
    plt.plot(sub.procs, sub.efficiency, "o-", color=c, label=f"n={n}")

plt.axhline(1.0, color="k", ls="--", label="Идеал E=1")
plt.xticks([1, 2, 3, 4, 5, 6])
plt.xlabel("Число процессов p")
plt.ylabel("Эффективность E = S/p")
plt.title("Эффективность (MPI)")
plt.ylim(0, 1.1)
plt.grid(True, which="both", alpha=0.3)
plt.legend()
plt.tight_layout()
plt.savefig("efficiency_mpi.png", dpi=150)