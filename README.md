# 🧠 OS Execution Trace Simulator (C++)

This project simulates core operating system behavior by parsing execution trace files and emulating interrupts, system calls (SYSCALL, END_IO), fork, and exec operations. It models low-level OS mechanics such as context switching, vector table mapping, and process control blocks (PCBs).

## 🚀 Key Features

- 🧾 **Trace-Based Simulation**  
  Parses a trace file and executes events in order (CPU, SYSCALL, END_IO, FORK, EXEC).

- ⚙️ **Interrupt and Syscall Handling**  
  Uses a vector table and simulates ISR execution, PC updates, and kernel mode switching.

- 🧠 **Fork/Exec Modeling**  
  Handles dynamic process creation and memory partition allocation for `exec()` calls.

- 🧩 **Memory Partition Management**  
  Best-fit allocation algorithm for loading executables into available memory partitions.

- 📋 **Output Logging**  
  Generates detailed logs in `execution_*.txt` and `system_status_*.txt`.

## 📂 Project Structure

📁 CPP-OS-EXECUTION-SIMULATOR

├── interrupts_.cpp / .h → Interrupt handling logic

├── Part_II_process1/2.cpp → Execution logic for processes

├── test.sh → Shell script to test the simulation

├── external_files_.txt → Input files (program names & sizes)

├── trace_.txt → Execution trace input

├── program.txt → Simulated program traces

├── system_status_.txt → Output of process status & memory

├── execution_.txt → Output of all simulated events


## 🧪 How to Run

### Compile

```bash
g++ -o os_simulator Part_II_process1.cpp interrupts.cpp -std=c++17
```

### Run

```
./os_simulator trace_101155583_101276841.txt
```

OR use the provided shell script:

```
bash test_101155583_101276841.sh
```


## 📎 Sample Output

Output logs will be saved to:

execution_101155583_101276841.txt

system_status_101155583_101276841.txt

These files show the lifecycle of each process, memory allocations, interrupts, and context switches.

## 👨‍💻 Author

Shahrik Amin