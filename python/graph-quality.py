import csv
import os
import matplotlib.pyplot as plt

folder = r"C:\Users\pc monde\Desktop\projet_knapsack\results"

n, p1, p2 = [], [], []
with open(os.path.join(folder, "table_quality.csv"), newline="") as f:
    reader = csv.DictReader(f)
    for row in reader:
        n.append(int(row["n"]))
        p1.append(float(row["S1_pct_of_S3"]))
        p2.append(float(row["S2_pct_of_S3"]))

plt.figure(figsize=(8, 5))
plt.plot(n, p1, marker="o", label="S1: highest value first")
plt.plot(n, p2, marker="s", label="S2: lowest weight first")
plt.axhline(100, color="gray", linestyle="--", label="S3 (optimal) = 100%")
plt.xscale("log")
plt.xlabel("Number of items n (log scale)")
plt.ylabel("Average value obtained (% of the optimal value)")
plt.title("Fractional knapsack: solution quality of S1 and S2 compared to S3")
plt.legend()
plt.grid(True, which="both", alpha=0.3)
plt.tight_layout()
plt.savefig(os.path.join(folder, "graph_quality.png"), dpi=200)
plt.show()