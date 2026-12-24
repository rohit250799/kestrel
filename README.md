**When is this project needed:**
Suppose the equities research group runs signal studies on NASDAQ order-level data. They parse ITCH with an ad-hoc Python script that takes hours per day-file. It silently drops message types it does not
understand, and produces quote tables nobody can reproduce bit-for-bit. So, when 2 studies disagree on the same symbol-day and nobody can say which was correct - it represents a catastrophic failure. This is 
an attempt to fix such a problem.

**What it does on completion:**
- A C++ engine that reconstructs the full NASDAQ order book from the raw ITCH 5.0 file, fast, with a reproducible state digest so any 2 runs can be compared in one line
- The same engine running as a network feed handler: consuming MoldUDP64 over UDP Multicast from a replay process, detecting sequence gaps, recovering them, and ending in the identical book state as the file path
- A kdb+ capture stack (tickerplant -> RDB -> date-partitioned HDB) holding quotes and trades for a 20-symbol universe, with analytics queries the researchers can call directly
- An independent Python reference that proves the C++ engine correct, plus a short microstructure report showing understanding of the data


**Commands that can be currently used to check things out:**
- just clean
- just build release
- just run release itch_stat
- just run release itch_filter
- just build debug
- just run debug itch_stat
- just run debug itch_filter
- gdb ./build/{{preset}}/kestrel where preset = release/debug (to start the debugger)
- Add breakpoint in gdb debugger:
Suppose you want to add a breakpoint at: line of  cpp/itch_stat/src/itch_stat_json.cpp file
use command  - break cpp/itch_stat/src/itch_stat_json.cpp:101

- Load breakpoint from file bp.txt in gdb debugger:
Enter the debugger shell and use the command - **source bp.txt** to load the breakpoints
- Once inside the gdb shell, you can run the program using: **run itch_stat** or **run itch_filter** commands

- To produce a machine fingerprint, navigate to the root directory and check if the file **produce_machine_fingerprint.sh** in bench/ has executable permission. If not, grant it using **chmod +x {filename}**
- Once permission is granted, run it from the terminal using the command: **bench/produce_machine_fingerprint.sh**
- Run the machine fingerprint script from the root directory of the terminal using the command: **just run_machine_fingerprint_script itch_filter debug** 

To build and run the tests with GoogleTest, use the following commands from the terminal (maintain sequence from the root dir/):
- just clean
- cmake -S . -B build
- cmake --build build
- cd build && ctest
- ctest --rerun-failed --output-on-failure

![Running tests from GoogleTest](screenshots/run_unit_tests_with_google_test.png)

To try out ITCH Head, use the below commands:
- **just run debug itch_head --bytes 1000** - to write the first 1000 bytes from the input file to a new valid ITCH file. Replace 1000 with the number of top bytes you want to be written to new valid file
- **just run debug itch_head --msgs 210** - to write the first 210 messages from the input file to a new valid ITCH file. Replace 210 with the number of top messages you want to be written to new valid file

How it looks like after generation:
![Generated machine fingerprint](screenshots/generated_machine_fingerprint.png)

- To check about major page faults, use the command: **sudo perf stat -e major-faults ./build/debug/kestrel itch_filter** (debug is the preset name, replace it with release if using the release preset)

How the ITCH stat results are shown in JSON format (with each message type frequency displayed as values)
![Itch Stat Json display](screenshots/itch_stat_json.png)

How ITCH Filter looks like: In Universe stock locate map, the keys are uint64_t type derived from the Stock symbol and its value is the stock locate code for that key
![ITCH Filter display](screenshots/run_itch_filter.png)
