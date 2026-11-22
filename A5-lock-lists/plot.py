import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv("results.csv")
g = df.groupby(["type", "threads"])["ops_per_sec"].agg(["mean", "std"]).reset_index()

plt.figure(figsize=(7, 4.5))
for name, label, marker in [("global", "Global lock", "o"), ("hoh", "Hand-over-hand", "s")]:
    d = g[g["type"] == name]
    plt.errorbar(d["threads"], d["mean"], yerr=d["std"], marker=marker, capsize=3, label=label)

plt.xscale("log", base=2)
plt.xticks([1, 2, 4, 8, 16, 32, 64], [1, 2, 4, 8, 16, 32, 64])
plt.xlabel("Number of threads")
plt.ylabel("Throughput (ops/sec)")
plt.title("Concurrent linked list throughput (M1 Air, 8 cores, 20% updates)")
plt.grid(True, alpha=0.3)
plt.legend()
plt.tight_layout()
plt.savefig("throughput.png", dpi=200)