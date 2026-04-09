import numpy as np
import matplotlib.pyplot as plt
import os

def calculate_cdf(data):
    """Calculates the exact theoretical CDF for an array of values."""
    sorted_data = np.sort(data)
    p = np.arange(1, len(sorted_data) + 1) / len(sorted_data)
    return sorted_data, p

def plot_queue_cdf():
    # File paths
    dctcp_file = "fattree_cdf_ns3__TcpDctcp.txt"
    g_dctcp_file = "fattree_cdf_ns3__TcpNewReno.txt"

    # Read data - we only need the second column (queue lengths)
    dctcp_ql = []
    g_dctcp_ql = []
    
    if os.path.exists(dctcp_file):
        data = np.loadtxt(dctcp_file)
        if data.ndim == 2:
            dctcp_ql = data[:, 1]
    
    if os.path.exists(g_dctcp_file):
        data = np.loadtxt(g_dctcp_file)
        if data.ndim == 2:
            g_dctcp_ql = data[:, 1]

    if len(dctcp_ql) == 0 and len(g_dctcp_ql) == 0:
        print("Error: No data found in the provided files.")
        return

    # Calculate CDFs
    dctcp_x, dctcp_y = calculate_cdf(dctcp_ql) if len(dctcp_ql) > 0 else ([], [])
    g_dctcp_x, g_dctcp_y = calculate_cdf(g_dctcp_ql) if len(g_dctcp_ql) > 0 else ([], [])

    # Styling suitable for academic papers
    plt.style.use('default')
    fig, ax = plt.subplots(figsize=(6, 4))
    
    # Customize axis lines
    ax.spines['top'].set_visible(True)
    ax.spines['right'].set_visible(True)
    for spine in ax.spines.values():
        spine.set_color('black')
        spine.set_linewidth(1.5)

    ax.tick_params(axis='both', which='major', labelsize=12, width=1.5, length=5)
    
    # Plot data
    if len(dctcp_x) > 0:
        ax.plot(dctcp_x, dctcp_y, label="G-DCTCP", color='blue', linestyle='-', linewidth=2.5)
    
    if len(g_dctcp_x) > 0:
        ax.plot(g_dctcp_x, g_dctcp_y, label="NewReno", color='green', linestyle='--', linewidth=2.5)

    # Labels and limits
    ax.set_xlabel('Queue Length (packets)', fontsize=14, weight='bold')
    ax.set_ylabel('Cumulative Fraction', fontsize=14, weight='bold')
    
    # Find max queue length between both datasets for x-axis scaling
    max_q = 0
    if len(dctcp_x) > 0: max_q = max(max_q, dctcp_x[-1])
    if len(g_dctcp_x) > 0: max_q = max(max_q, g_dctcp_x[-1])
    
    ax.set_xlim(left=0, right=max_q * 1.05 if max_q > 0 else 500)
    ax.set_ylim(bottom=0.0, top=1.0)
    
    # Grid and Legend
    ax.grid(True, linestyle=':', color='gray', alpha=0.7)
    ax.legend(loc='lower right', fontsize=12, frameon=True, edgecolor='black', fancybox=False)

    # Tight layout ensures no clipping
    plt.tight_layout()

    # Save output
    output_filename = "4.1.png"
    plt.savefig(output_filename, dpi=300, bbox_inches='tight')
    print(f"Plot successfully saved as {output_filename}")

if __name__ == "__main__":
    plot_queue_cdf()
