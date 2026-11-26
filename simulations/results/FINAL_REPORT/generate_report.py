from pathlib import Path
import re
import csv
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = Path("simulations/results")
OUT = ROOT / "FINAL_REPORT"

FILES = {
    "Baseline": ROOT / "SLA_MARGIN_50MBPS" / "General-#0.sca",
    "Link Failure": ROOT / "LINK_FAILURE_TEST" / "General-#0.sca",
}

def read_scalars(path):
    result = {}
    pattern = re.compile(
        r"^scalar SLA_GuardNetwork\.slaGuard (\S+) ([\deE+.-]+)"
    )
    with path.open() as f:
        for line in f:
            m = pattern.match(line)
            if m:
                result[m.group(1)] = float(m.group(2))
    return result

data = {name: read_scalars(path) for name, path in FILES.items()}

required = [
    "GOLD_throughput_Mbps",
    "SILVER_throughput_Mbps",
    "BESTEFFORT_throughput_Mbps",
    "GOLD_SLA_violations",
    "SILVER_SLA_violations",
    "BESTEFFORT_SLA_violations",
]

for name, values in data.items():
    missing = [key for key in required if key not in values]
    if missing:
        raise RuntimeError(f"{name} is missing scalar values: {missing}")

# 1. Throughput comparison
classes = ["GOLD", "SILVER", "BESTEFFORT"]
labels = ["Gold", "Silver", "Best Effort"]
x = list(range(len(classes)))
width = 0.36

fig, ax = plt.subplots(figsize=(9, 5))
for offset, (name, values) in zip([-width/2, width/2], data.items()):
    heights = [values[f"{c}_throughput_Mbps"] for c in classes]
    ax.bar([i + offset for i in x], heights, width, label=name)

ax.set_xticks(x)
ax.set_xticklabels(labels)
ax.set_ylabel("Throughput (Mbps)")
ax.set_title("SLA-GUARD: Normal vs Link-Failure Throughput")
ax.legend()
ax.grid(axis="y", alpha=0.3)
fig.tight_layout()
fig.savefig(OUT / "01_throughput_comparison.png", dpi=180)
plt.close(fig)

# 2. SLA violation comparison
fig, ax = plt.subplots(figsize=(9, 5))
for offset, (name, values) in zip([-width/2, width/2], data.items()):
    heights = [values[f"{c}_SLA_violations"] for c in classes]
    ax.bar([i + offset for i in x], heights, width, label=name)

ax.set_xticks(x)
ax.set_xticklabels(labels)
ax.set_ylabel("SLA violation count")
ax.set_title("SLA Violations: Normal vs Link Failure")
ax.legend()
ax.grid(axis="y", alpha=0.3)
fig.tight_layout()
fig.savefig(OUT / "02_sla_violations.png", dpi=180)
plt.close(fig)

# 3. Read per-second Gold and Silver application traffic vectors
def read_traffic(path):
    vector_ids = {}
    traffic = {
        "Gold": {s: 0.0 for s in range(35, 46)},
        "Silver": {s: 0.0 for s in range(35, 46)}
    }

    header = re.compile(
        r"^vector (\d+) SLA_GuardNetwork\.host(7|8)\.app\[0\] "
        r"packetReceived:vector\(packetBytes\)"
    )

    with path.open() as f:
        for line in f:
            m = header.match(line)
            if m:
                vector_ids[m.group(1)] = "Silver" if m.group(2) == "7" else "Gold"

    if not vector_ids:
        raise RuntimeError(f"No Gold/Silver application vectors found in {path}")

    with path.open() as f:
        for line in f:
            parts = line.split()
            if len(parts) != 4 or parts[0] not in vector_ids:
                continue
            try:
                t = float(parts[2])
                value = float(parts[3])
                second = int(t)
                if 35 <= second <= 45:
                    traffic[vector_ids[parts[0]]][second] += value
            except ValueError:
                continue

    return traffic

baseline_traffic = read_traffic(ROOT / "SLA_MARGIN_50MBPS" / "General-#0.vec")
failure_traffic = read_traffic(ROOT / "LINK_FAILURE_TEST" / "General-#0.vec")

seconds = list(range(35, 46))

fig, axes = plt.subplots(2, 1, figsize=(10, 8), sharex=True)
for ax, traffic_class in zip(axes, ["Gold", "Silver"]):
    ax.plot(seconds, [baseline_traffic[traffic_class][s] / 1e6 for s in seconds],
            marker="o", label="Normal baseline")
    ax.plot(seconds, [failure_traffic[traffic_class][s] / 1e6 for s in seconds],
            marker="s", label="Link failure test")
    ax.axvline(40, linestyle="--", label="Link failure at 40s")
    ax.axvline(43, linestyle=":", label="Recovery at 43s")
    ax.set_ylabel("Received MB per second")
    ax.set_title(f"{traffic_class} Traffic")
    ax.grid(alpha=0.3)
    ax.legend()

axes[-1].set_xlabel("Simulation time (seconds)")
fig.suptitle("SLA-GUARD: Traffic During Link Failure and Recovery")
fig.tight_layout()
fig.savefig(OUT / "03_failure_recovery_traffic.png", dpi=180)
plt.close(fig)

# 4. Export scalar comparison CSV
with (OUT / "comparison_results.csv").open("w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow(["Metric", "Baseline", "Link Failure"])
    metrics = [
        ("Gold throughput (Mbps)", "GOLD_throughput_Mbps"),
        ("Silver throughput (Mbps)", "SILVER_throughput_Mbps"),
        ("Best Effort throughput (Mbps)", "BESTEFFORT_throughput_Mbps"),
        ("Gold SLA violations", "GOLD_SLA_violations"),
        ("Silver SLA violations", "SILVER_SLA_violations"),
        ("Best Effort SLA violations", "BESTEFFORT_SLA_violations"),
        ("Traffic engineering actions", "traffic_engineering_actions"),
        ("Final BE rate (bps)", "final_best_effort_rate_bps"),
    ]
    for label, key in metrics:
        writer.writerow([
            label,
            data["Baseline"].get(key, "N/A"),
            data["Link Failure"].get(key, "N/A")
        ])

# 5. Export per-second traffic CSV
with (OUT / "per_second_traffic.csv").open("w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow(["Second", "Baseline Gold bytes", "Failure Gold bytes",
                     "Baseline Silver bytes", "Failure Silver bytes"])
    for s in seconds:
        writer.writerow([
            s,
            baseline_traffic["Gold"][s],
            failure_traffic["Gold"][s],
            baseline_traffic["Silver"][s],
            failure_traffic["Silver"][s]
        ])

# 6. Write report summary
with (OUT / "PROJECT_RESULTS_SUMMARY.txt").open("w") as f:
    f.write("SLA-GUARD PROJECT RESULTS\n")
    f.write("========================\n\n")
    f.write("Normal baseline compared with backbone link failure test.\n")
    f.write("Failure configured at 40s; recovery configured at 43s.\n\n")
    for name, values in data.items():
        f.write(f"{name}\n")
        f.write("-" * len(name) + "\n")
        for key in required + [
            "traffic_engineering_actions",
            "final_best_effort_rate_bps",
            "unknown_packets",
            "mismatched_packets"
        ]:
            if key in values:
                f.write(f"{key}: {values[key]}\n")
        f.write("\n")
    f.write("Traffic vector analysis:\n")
    f.write("Compare per_second_traffic.csv and graph 03 for the outage "
            "and recovery pattern.\n")
    f.write("Note: aggregate throughput includes the outage interval.\n")

print("REPORT GENERATION SUCCESSFUL")
print("Output folder:", OUT.resolve())
for p in sorted(OUT.iterdir()):
    if p.is_file() and p.name != "generate_report.py":
        print(f"{p.name} ({p.stat().st_size / 1024:.1f} KB)")
