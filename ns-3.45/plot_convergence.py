import numpy as np
import matplotlib.pyplot as plt
import os

# ==========================================
# CONFIGURATION
# ==========================================
FILE_IN = 'triangle_convergence_ns3__TcpBbr.txt'
OUTPUT_FILE = '2.3.4.png'

def plot_convergence():
    if not os.path.exists(FILE_IN):
        print(f"Error: Data file '{FILE_IN}' is missing.")
        return

    # Load data
    try:
        data = np.loadtxt(FILE_IN)
    except Exception as e:
        print(f"Error reading data: {e}")
        return

    # Ensure data has at least 6 columns
    if data.shape[1] < 6:
        print("Error: The file does not contain enough columns (expected at least 6).")
        return

    time = data[:, 0]
    flow1 = data[:, 1]
    flow2 = data[:, 2]
    flow3 = data[:, 3]
    flow4 = data[:, 4]
    flow5 = data[:, 5]

    # Academic styling based on the attached classic generic plot 
    plt.rcParams.update({
        'font.family': 'sans-serif',
        'font.size': 14,
        'axes.labelsize': 14,
        'xtick.labelsize': 12,
        'ytick.labelsize': 12,
        'legend.fontsize': 11,
        'figure.figsize': (6, 4.5),   # slightly taller to accommodate the legend
        'axes.linewidth': 1.0, 
        'axes.edgecolor': 'black',
        'axes.facecolor': 'white', 
        'axes.grid': False,
    })

    fig, ax = plt.subplots()

    # Match typical default colors that resemble the image
    colors = ['#4c72b0', '#c44e52', '#8172b2', '#55a868', '#64b5cd'] 

    # Plot the 5 flows
    linewidth = 1.0
    ax.plot(time, flow1, linestyle='-', color=colors[0], linewidth=linewidth, label='-Flow 1')
    ax.plot(time, flow2, linestyle='-', color=colors[1], linewidth=linewidth, label='-Flow 2')
    ax.plot(time, flow3, linestyle='-', color=colors[2], linewidth=linewidth, label='-Flow 3')
    ax.plot(time, flow4, linestyle='-', color=colors[3], linewidth=linewidth, label='-Flow 4')
    ax.plot(time, flow5, linestyle='-', color=colors[4], linewidth=linewidth, label='-Flow 5')

    # Axes labels (bolded as in the image)
    ax.set_xlabel('Time (seconds)', weight='bold')
    ax.set_ylabel('Throughput (Gbps)', weight='bold')

    # Limits and Ticks
    ax.set_xlim([0, 300])
    ax.set_ylim([0.0, 0.012])
    ax.set_yticks(np.arange(0.0, 0.013, 0.002))

    # Match the image's lacking top/right spines, but fulfill the bounding box criteria 
    # (By default all 4 are visible; we'll leave all 4 since you specified 'bounding box borders')
    # If the user strictly prefers the open "top/right hidden" layout like Microsoft Excel 2010 default:
    ax.spines['top'].set_visible(False)
    ax.spines['right'].set_visible(False)

    # Legend - centered in the upper area, frame removed as in image
    ax.legend(loc='upper center', bbox_to_anchor=(0.5, 0.95), frameon=False,
              handlelength=0, handletextpad=0) # Removing standard line drawing from custom label texts matching Excel style

    # Actually let's use standard matplotlib legend style to be safe, replacing the '-Flow' with standard labels:
    ax.legend(['Flow 1', 'Flow 2', 'Flow 3', 'Flow 4', 'Flow 5'], 
              loc='upper center', bbox_to_anchor=(0.5, 0.9), frameon=False, 
              handlelength=1.5)

    plt.tight_layout()
    plt.savefig(OUTPUT_FILE, dpi=300, bbox_inches='tight')
    print(f"Plot successfully saved to {OUTPUT_FILE}")

if __name__ == '__main__':
    plot_convergence()
