import numpy as np
import matplotlib.pyplot as plt
import os

def calculate_cdf(data):
    """Calculates the exact theoretical CDF for an array of values."""
    sorted_data = np.sort(data)
    p = np.arange(1, len(sorted_data) + 1) / len(sorted_data)
    return sorted_data, p

def plot_queue_cdf():
    # File paths (Update file4 with your actual 4th file name)
    file1 = "longlived_queue_ns3__TcpGradientDctcp.txt"
    file2 = "longlived_queue_ns3__TcpBbr.txt"
    file3 = "longlived_queue_ns3__TcpNewReno.txt"
    file4 = "longlived_queue_ns3__TcpHighSpeed.txt" 

    # Read data - we only need the second column (queue lengths)
    data1_ql = []
    data2_ql = []
    data3_ql = []
    data4_ql = []
    
    if os.path.exists(file1):
        data = np.loadtxt(file1)
        if data.ndim == 2:
            data1_ql = data[:, 1]
    
    if os.path.exists(file2):
        data = np.loadtxt(file2)
        if data.ndim == 2:
            data2_ql = data[:, 1]

    if os.path.exists(file3):
        data = np.loadtxt(file3)
        if data.ndim == 2:
            data3_ql = data[:, 1]

    if os.path.exists(file4):
        data = np.loadtxt(file4)
        if data.ndim == 2:
            data4_ql = data[:, 1]

    if len(data1_ql) == 0 and len(data2_ql) == 0 and len(data3_ql) == 0 and len(data4_ql) == 0:
        print("Error: No data found in the provided files.")
        return

    # Calculate CDFs
    x1, y1 = calculate_cdf(data1_ql) if len(data1_ql) > 0 else ([], [])
    x2, y2 = calculate_cdf(data2_ql) if len(data2_ql) > 0 else ([], [])
    x3, y3 = calculate_cdf(data3_ql) if len(data3_ql) > 0 else ([], [])
    x4, y4 = calculate_cdf(data4_ql) if len(data4_ql) > 0 else ([], [])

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
    if len(x1) > 0:
        ax.plot(x1, y1, label="G-DCTCP", color='blue', linestyle='-', linewidth=2.5)
    
    if len(x2) > 0:
        ax.plot(x2, y2, label="Bbr", color='green', linestyle='--', linewidth=2.5)

    if len(x3) > 0:
        ax.plot(x3, y3, label="NewReno", color='red', linestyle='-.', linewidth=2.5)

    if len(x4) > 0:
        # Added a 4th line style: dotted purple. Update the label as needed.
        ax.plot(x4, y4, label="High-Speed", color='purple', linestyle=':', linewidth=2.5)

    # Labels and limits
    ax.set_xlabel('Queue Length (packets)', fontsize=14, weight='bold')
    ax.set_ylabel('Cumulative Fraction', fontsize=14, weight='bold')
    
    # Find max queue length between datasets for x-axis scaling
    max_q = 0
    if len(x1) > 0: max_q = max(max_q, x1[-1])
    if len(x2) > 0: max_q = max(max_q, x2[-1])
    if len(x3) > 0: max_q = max(max_q, x3[-1])
    if len(x4) > 0: max_q = max(max_q, x4[-1])
    
    ax.set_xlim(left=0, right=max_q * 1.05 if max_q > 0 else 500)
    ax.set_ylim(bottom=0.0, top=1.0)
    
    # Grid and Legend
    ax.grid(True, linestyle=':', color='gray', alpha=0.7)
    ax.legend(loc='lower right', fontsize=12, frameon=True, edgecolor='black', fancybox=False)

    # Tight layout ensures no clipping
    plt.tight_layout()

    # Save output
    output_filename = "2.1.png"
    plt.savefig(output_filename, dpi=300, bbox_inches='tight')
    print(f"Plot successfully saved as {output_filename}")

if __name__ == "__main__":
    plot_queue_cdf()