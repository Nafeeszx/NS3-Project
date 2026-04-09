import numpy as np
import matplotlib.pyplot as plt
import os

# ==========================================
# CONFIGURATION
# ==========================================
FILE_DCTCP = 'gdctcp_1gbps.txt'
FILE_TCP = 'tcp_1gbps.txt'
OUTPUT_FILE = 'throughput_1gbps.png'
# ==========================================

def plot_throughput():
    # 1. Read the data
    if not os.path.exists(FILE_DCTCP) or not os.path.exists(FILE_TCP):
        print("Error: Data files are missing. Please ensure both .txt files exist.")
        return

    # Load data (skipping the header row implicitly if it starts with #)
    dctcp_data = np.loadtxt(FILE_DCTCP)
    tcp_data = np.loadtxt(FILE_TCP)

    dctcp_k, dctcp_thr = dctcp_data[:, 0], dctcp_data[:, 1]
    tcp_k, tcp_thr = tcp_data[:, 0], tcp_data[:, 1]

    # 2. Configure styling to match the provided image
    plt.rcParams.update({
        'font.family': 'sans-serif',
        'font.size': 14,
        'axes.labelsize': 16,
        'xtick.labelsize': 14,
        'ytick.labelsize': 14,
        'legend.fontsize': 14,
        'figure.figsize': (5, 3.5), # Matched to the aspect ratio of the image
    })

    fig, ax = plt.subplots()

    # 3. Plot the data
    # DCTCP: solid black line with large '+' markers
    ax.plot(dctcp_k, dctcp_thr, linestyle='-', color='black', 
            linewidth=2.0, marker='+', markersize=14, markeredgewidth=2.0, 
            label='DCTCP')

    # TCP: dashed grey/black line
    # (Plotting as a simple line spanning from K=0 to K=100)
    ax.plot(tcp_k, tcp_thr, linestyle='--', color='gray', 
            linewidth=1.5, dashes=(4, 4), label='TCP')

    # 4. Set Axes and Limits
    ax.set_xlabel('K')
    ax.set_ylabel('Throughput (Gbps)')
    
    # Match the X-axis ticks exactly
    ax.set_xlim([0, 105])
    ax.set_xticks([0, 20, 40, 60, 80, 100])
    
    # Set Y-axis to clearly show the 0.98 to 1.0 convergence
    # (If we start from 0 like the 10Gbps graph, the curve will look completely flat. 
    # Adjusting bottom to 0.95 so the convergence is visually clear).
    ax.set_ylim([0.95, 1.01])
    ax.set_yticks([0.95, 0.96, 0.97, 0.98, 0.99, 1.00, 1.01])

    # Remove top and right spines to mimic the clean look of the original plot
    ax.spines['top'].set_visible(False)
    ax.spines['right'].set_visible(False)

    # 5. Legend
    # Placed in the middle-left area, with no bounding box, just like the image
    ax.legend(loc='center left', frameon=False, bbox_to_anchor=(0.1, 0.4))

    # Adjust layout to prevent clipping
    plt.tight_layout()

    # 6. Save the output
    plt.savefig(OUTPUT_FILE, dpi=300, bbox_inches='tight')
    print(f"Plot successfully saved as {OUTPUT_FILE}")

if __name__ == '__main__':
    plot_throughput()