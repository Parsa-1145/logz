import pandas as pd
import matplotlib.pyplot as plt
import numpy as np

# ======================
# CONFIGURATION SECTION
# ======================
CSV_FILE = "./build/tests/logging_benchmark.csv"
OUTPUT_FILE = "logging_histograms_dark.png"
DPI = 300
BIN_COUNT = 30

# ======================
# DARK MODE STYLING
# ======================
# Define colors
BG_COLOR = '#121212'       # Very dark gray (almost black)
AX_COLOR = '#1e1e1e'       # Slightly lighter for the plot area
TEXT_COLOR = '#e0e0e0'     # Off-white for text
GRID_COLOR = '#333333'     # Dark gray for grid lines

# Apply global settings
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
# Read CSV file
df = pd.read_csv(CSV_FILE)
# Verify required columns exist
required_cols = ["async_time_ns", "sync_time_ns", "async_misses"]
if not all(col in df.columns for col in required_cols):
    raise ValueError(f"CSV must contain columns: {required_cols}")

# ======================
# PLOT CREATION
# ======================
fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12, 5), dpi=DPI)
fig2, (ax3) = plt.subplots(1, 1, figsize=(12, 5), dpi=DPI)

# Set figure background explicitly (sometimes rcParams doesn't catch it immediately)
fig.patch.set_facecolor(BG_COLOR)
fig2.patch.set_facecolor(BG_COLOR)

plt.suptitle("Logging Time Distributions", fontsize=16, fontweight='bold', color=TEXT_COLOR)

# --- Async Histogram ---
# Changed color to 'cyan' for better visibility on dark backgrounds
ax1.hist(df["async_time_ns"], bins=BIN_COUNT, color='cyan', edgecolor='white', alpha=0.7)
ax1.set_title("Async Logging", fontsize=12, fontweight='bold')
ax1.set_xlabel("Time (nanoseconds)", fontsize=10)
ax1.set_ylabel("Frequency", fontsize=10)
ax1.grid(axis='y', alpha=0.3, color=GRID_COLOR) # Set grid color

# --- Sync Histogram ---
# Changed color to 'magenta' or 'orange' for contrast
ax2.hist(df["sync_time_ns"], bins=BIN_COUNT, color='magenta', edgecolor='white', alpha=0.7)
ax2.set_title("Sync Logging", fontsize=12, fontweight='bold')
ax2.set_xlabel("Time (nanoseconds)", fontsize=10)
ax2.set_ylabel("Frequency", fontsize=10)
ax2.grid(axis='y', alpha=0.3, color=GRID_COLOR) # Set grid color

ax3.hist(df["async_misses"], bins=BIN_COUNT, color='magenta', edgecolor='white', alpha=0.7)
ax3.set_title("Async misses", fontsize=12, fontweight='bold')
ax3.set_xlabel("Misses (count)", fontsize=10)
ax3.set_ylabel("Frequency", fontsize=10)
ax3.grid(axis='y', alpha=0.3, color=GRID_COLOR) # Set grid color

# Add median lines for comparison
async_median = np.median(df["async_time_ns"])
sync_median = np.median(df["sync_time_ns"])

# Changed median line color to yellow for visibility
ax1.axvline(async_median, color='yellow', linestyle='--', label=f'Median: {async_median:.0f} ns')
ax1.legend(facecolor=AX_COLOR, edgecolor=TEXT_COLOR, labelcolor=TEXT_COLOR)

ax2.axvline(sync_median, color='yellow', linestyle='--', label=f'Median: {sync_median:.0f} ns')
ax2.legend(facecolor=AX_COLOR, edgecolor=TEXT_COLOR, labelcolor=TEXT_COLOR)

# Adjust layout and save
plt.tight_layout(rect=[0, 0, 1, 0.95])
plt.show()

print(f"Async median: {async_median:.0f} ns | Sync median: {sync_median:.0f} ns")