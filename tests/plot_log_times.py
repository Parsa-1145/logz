import pandas as pd
import matplotlib.pyplot as plt
import numpy as np

# ======================
# CONFIGURATION SECTION
# ======================
CSV_FILE = "./build/tests/logging_benchmark.csv"
OUTPUT_FILE = "logging_times_dark.png"
DPI = 300

# ======================
# DARK MODE STYLING
# ======================
BG_COLOR = '#121212'
AX_COLOR = '#1e1e1e'
TEXT_COLOR = '#e0e0e0'
GRID_COLOR = '#333333'

plt.rcParams['figure.facecolor'] = BG_COLOR
plt.rcParams['axes.facecolor'] = AX_COLOR
plt.rcParams['text.color'] = TEXT_COLOR
plt.rcParams['axes.labelcolor'] = TEXT_COLOR
plt.rcParams['xtick.color'] = TEXT_COLOR
plt.rcParams['ytick.color'] = TEXT_COLOR
plt.rcParams['axes.titlecolor'] = TEXT_COLOR
plt.rcParams['axes.edgecolor'] = TEXT_COLOR

# ======================
# DATA PROCESSING
# ======================
df = pd.read_csv(CSV_FILE)

required_cols = ["default_logger_time", "fast_logger_time"]
if not all(col in df.columns for col in required_cols):
    raise ValueError(f"CSV must contain columns: {required_cols}")

default_times = df["default_logger_time"].astype(int)
fast_times = df["fast_logger_time"].astype(int)

# ======================
# PLOT CREATION
# ======================
fig, ax = plt.subplots(figsize=(12, 5), dpi=DPI)
fig.patch.set_facecolor(BG_COLOR)

plt.title("Logger Performance Comparison", fontsize=16, fontweight='bold')

# Plot both series
ax.plot(default_times, color='orange', alpha=0.8, label="Default Logger")
ax.plot(fast_times, color='cyan', alpha=0.8, label="Fast Logger")

ax.set_xlabel("Run index")
ax.set_ylabel("Time (nanoseconds)")
ax.grid(alpha=0.3, color=GRID_COLOR)

# Median lines
default_median = np.median(default_times)
fast_median = np.median(fast_times)

ax.axhline(default_median, color='orange', linestyle='--',
           label=f'Default median: {default_median:.0f} ns')

ax.axhline(fast_median, color='cyan', linestyle='--',
           label=f'Fast median: {fast_median:.0f} ns')

ax.legend(facecolor=AX_COLOR, edgecolor=TEXT_COLOR, labelcolor=TEXT_COLOR)

plt.tight_layout()
plt.savefig(OUTPUT_FILE, dpi=DPI, facecolor=fig.get_facecolor())
plt.show()
