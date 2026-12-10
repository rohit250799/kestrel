# Kestrel task runner. Install: `sudo dnf install just` (or `cargo install just`).

# Usage examples:
#   just build            -> release build (default)
#   just build debug      -> debug build
#   just test             -> run all tests (debug)
#   just valgrind         -> leak check on main binary
#   just bench            -> run the benchmark
# Run `just --list` to see every recipe.

set shell := ["bash", "-uc"]

# ---- run scripts -------------------------------------------------

run_machine_fingerprint_script mode preset="release":
    ./bench/produce_machine_fingerprint.sh {{mode}} {{preset}}

# ---- configure / build -------------------------------------------------

configure preset="release":
    cmake --preset {{preset}}

build preset="release": (configure preset)
    cmake --build --preset {{preset}}

debug: (build "debug")

# ---- run -----------------------------------------------------------------

run preset="release" *args: (build preset)
    sudo build/{{preset}}/kestrel {{args}}

# ---- debug -----------------------------------------------------------------

find-error preset="debug": (build preset)
    sudo gdb -batch -ex run -ex backtrace -ex quit build/{{preset}}/kestrel

# ---- housekeeping -----------------------------------------------------------------

format: (configure "debug")
    cmake --build --preset debug --target format

clean:
    rm -rf build
    rm 12302019.NASDAQ_ITCH50_filtered.bin
    rm 12302019.NASDAQ_ITCH50_new_valid_itch_head.bin

clean-preset preset:
    rm -rf build/{{preset}}
