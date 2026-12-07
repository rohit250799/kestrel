echo "Machine fingerprint"

OUT_DIR="/media/coding/Quant_projects/kestrel/bench/raw/"

TIMESTAMP=$(date +"%Y-%m-%d_%H-%M-%S")
OUT_FILE="$OUT_DIR/sysinfo_${TIMESTAMP}.txt"

{
    echo "Date & Time:  $(date '+%Y-%m-%d %H:%M:%S %Z')"
    echo "Hostname:     $(hostname)"
    echo "CPU:          $(lscpu | awk -F: '/Model name/ {gsub(/^[ \t]+/, "", $2); print $2}')"
    echo "GCC:          $(gcc --version 2>/dev/null | head -n1 || echo 'Not installed')"
    echo "Kernel:       $(uname -r)"
    echo "Power:        $(powerprofilesctl get 2>/dev/null || cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor 2>/dev/null || echo 'N/A')"
    echo "Commit Hash:  $(git rev-parse --short HEAD 2>/dev/null || echo 'Not in a git repo')"
} | tee "$OUT_FILE"
