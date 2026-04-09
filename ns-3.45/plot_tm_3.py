import numpy as np
import matplotlib.pyplot as plt
import os

# ==========================================
# CONFIGURATION
# ==========================================
FILE_DCTCP = 'triangle_timeseries_ns3__TcpHighSpeed.txt'
FILE_GDCTCP = 'triangle_timeseries_ns3__TcpGradientDctcp.txt'
FILE_NEWRENO = 'triangle_timeseries_ns3__TcpNewReno.txt' # Added 3rd file
OUTPUT_FILE = '1.2.png'

# Time window for the X-axis (restrict to see micro-oscillations)
X_MIN = 10.0
X_MAX = 30.0
# ==========================================

def plot_timeseries():
    # 1. Read the data
    if not os.path.exists(FILE_DCTCP) or not os.path.exists(FILE_GDCTCP) or not os.path.exists(FILE_NEWRENO):
        print("Error: One or more data files are missing.")
        return

    # Load data using numpy (assuming [Time] [Queue_Length] format)
    dctcp_data = np.loadtxt(FILE_DCTCP)
    gdctcp_data = np.loadtxt(FILE_GDCTCP)
    newreno_data = np.loadtxt(FILE_NEWRENO)

    dctcp_time, dctcp_qlen = dctcp_data[:, 0], dctcp_data[:, 1]
    gdctcp_time, gdctcp_qlen = gdctcp_data[:, 0], gdctcp_data[:, 1]
    newreno_time, newreno_qlen = newreno_data[:, 0], newreno_data[:, 1]

    # 2. Configure academic styling
    plt.rcParams.update({
        'font.family': 'sans-serif',
        'font.size': 14,
        'axes.labelsize': 14,
        'xtick.labelsize': 12,
        'ytick.labelsize': 12,
        'legend.fontsize': 12,
        'figure.figsize': (8, 4),
        'axes.linewidth': 1.5,       # Standard black bounding box thickness
        'axes.edgecolor': 'black',
        'axes.facecolor': 'white',   # Clean white background
        'axes.grid': False,          # No heavy gridlines
    })

    fig, ax = plt.subplots()

    # 3. Plot the data according to specified styling
    # Standard DCTCP: solid black line
    ax.plot(dctcp_time, dctcp_qlen, linestyle='-', color='black', 
            linewidth=1.5, label='HighSpeed')

    # G-DCTCP: red dashed line
    ax.plot(gdctcp_time, gdctcp_qlen, linestyle='--', color='red', 
            linewidth=1.5, label='G-DCTCP')

    # NewReno (3rd File): blue dash-dot line
    ax.plot(newreno_time, newreno_qlen, linestyle='-.', color='blue', 
            linewidth=1.5, label='NewReno')

    # 4. Set Axes and Limits
    ax.set_xlabel('seconds')
    ax.set_ylabel('Inst. Queue Len (packets)')
    
    # Restrict X-axis to the requested narrow window
    ax.set_xlim([X_MIN, X_MAX])
    
    # Set lower Y-axis limit to 0 for proper queue length representation
    ax.set_ylim(bottom=0)

    # 5. Legend
    # Clean legend top right, with standard border
    ax.legend(loc='upper right', frameon=True, edgecolor='black', fancybox=False)

    # Adjust layout to prevent clipping
    plt.tight_layout()

    # 6. Save the output
    plt.savefig(OUTPUT_FILE, dpi=300, bbox_inches='tight')
    print(f"Successfully saved plot to {OUTPUT_FILE}")

if __name__ == '__main__':
    plot_timeseries()