import csv
import os
import matplotlib.pyplot as plt

folder = r"C:\Users\pc monde\Desktop\projet_knapsack\results"

n, t1, t2, t3 = [], [], [], []
with open(os.path.join(folder, "table_time.csv"), newline="") as f:
    reader = csv.DictReader(f)
    for row in reader:
        n.append(int(row["n"]))
        t1.append(float(row["avg_time_S1_us"]))
        t2.append(float(row["avg_time_S2_us"]))
        t3.append(float(row["avg_time_S3_us"]))

plt.figure(figsize=(8, 5))
plt.plot(n, t1, marker="o", label="S1: highest value first")
plt.plot(n, t2, marker="s", label="S2: lowest weight first")
plt.plot(n, t3, marker="^", label="S3: best value/weight ratio")
plt.xscale("log")
plt.yscale("log")
plt.xlabel("Number of items n (log scale)")
plt.ylabel("Average execution time (microseconds, log scale)")
plt.title("Fractional knapsack: execution time of the three greedy strategies")
plt.legend()
plt.grid(True, which="both", alpha=0.3)
plt.tight_layout()
plt.savefig(os.path.join(folder, "graph_time.png"), dpi=200)
plt.show()