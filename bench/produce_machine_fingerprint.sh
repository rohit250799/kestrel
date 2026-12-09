echo "Machine fingerprint"

OUT_DIR="/media/coding/Quant_projects/kestrel/bench/raw/"
ROOT_DIR=$(pwd)

TIMESTAMP=$(date +"%Y-%m-%d_%H-%M-%S")
OUT_FILE="$OUT_DIR/sysinfo_${TIMESTAMP}.txt"
MODE=$1
PRESET=$2

echo $MODE
echo $PRESET

hard_limit_memory_via_OS() {
    SYSTEMD_RUN=$(systemd-run --user --scope -p MemoryMax=2G -p MemorySwapMax=0 BINARY_DIR/$PRESET)
    echo "Systemd run done.. hard limit enforced"
}

check_page_faults() {
    set -x
    sudo perf stat \
        -e minor-faults,syscalls:sys_enter_read,syscalls:sys_enter_write,syscalls:sys_enter_mmap \
        "${ROOT_DIR}/build/${PRESET}/kestrel" "$MODE" 2>&1 >/dev/null
    set +x
    #PAGE_FAULTS=$(sudo perf stat -e minor-faults,syscalls:sys_enter_read,syscalls:sys_enter_write,syscalls:sys_enter_mmap ./build/$PRESET/kestrel $MODE)
}

{
    echo "Date & Time:          $(date '+%Y-%m-%d %H:%M:%S %Z')"
    echo "Hostname:             $(hostname)"
    echo "CPU:                  $(lscpu | awk -F: '/Model name/ {gsub(/^[ \t]+/, "", $2); print $2}')"
    echo "GCC:                  $(gcc --version 2>/dev/null | head -n1 || echo 'Not installed')"
    echo "Kernel:               $(uname -r)"
    echo "Power:                $(powerprofilesctl get 2>/dev/null || cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor 2>/dev/null || echo 'N/A')"
    echo "Commit Hash:          $(git rev-parse --short HEAD 2>/dev/null || echo 'Not in a git repo')"
    echo "Memory available: "   $(free -h)
    echo -e "\n--- Perf Stats ---"
    check_page_faults
    echo "Mode run: "           $MODE
    echo "Preset used: "        $PRESET
} | tee "$OUT_FILE"

#hard_limit_memory_via_OS

exit
