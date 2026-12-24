
# NETSHIELD
### CPU Architecture Simulator Using C

![Language](https://img.shields.io/badge/Language-C-blue)
![Standard](https://img.shields.io/badge/C- C11-informational)
![Project](https://img.shields.io/badge/Project-Computer%20Architecture-orange)
![Platform](https://img.shields.io/badge/Platform-Windows-lightgrey)

**NETSHIELD** is an educational 8-bit CPU Architecture Simulator developed using the C programming language. It demonstrates the fundamental concepts of computer architecture, including CPU registers, Arithmetic Logic Unit (ALU), instruction execution, memory management, and cache simulation.

The project provides a simplified model of how a processor fetches, decodes, and executes machine instructions.

---

## Project Overview

NETSHIELD simulates the internal operations of a simplified 8-bit accumulator-based CPU. It is designed to help students understand the relationship between processor components and how instructions are processed inside a computer system.

The simulator uses a console-based interface and standard C11.

## Key Features

- **8-bit CPU Simulation:** Models a simplified 8-bit processor.
- **Arithmetic Logic Unit (ALU):** Supports ADD, SUB, AND, OR, XOR, and NOT operations.
- **CPU Registers:** Includes ACC, R0–R3, PC, IR, MAR, and MDR.
- **Status Flags:** Supports Zero (Z), Carry (C), and Negative (N) flags.
- **Instruction Cycle:** Demonstrates the Fetch–Decode–Execute process.
- **Main Memory:** Simulates 256 bytes of memory.
- **Cache Simulation:** Implements a 4-line direct-mapped cache.
- **Write Policy:** Uses a write-through cache policy.
- **Instruction Set:** Supports basic data transfer, arithmetic, logical, and control-flow instructions.

## CPU Architecture

The simulator represents the following major components:

| Component | Description |
|---|---|
| ALU | Performs arithmetic and logical operations |
| ACC | Stores the accumulator result |
| R0–R3 | General-purpose register display |
| PC | Holds the program counter |
| IR | Stores the current instruction |
| MAR | Holds the memory address |
| MDR | Holds the memory data |
| Main Memory | Provides 256 bytes of simulated storage |
| Cache | Uses a 4-line direct-mapped structure |
| Flags | Maintains Zero, Carry, and Negative status |

## Instruction Set

| Instruction | Function |
|---|---|
| NOP | No operation |
| LDI | Load immediate value |
| LOAD | Load data from memory |
| STORE | Store data into memory |
| ADD | Addition |
| SUB | Subtraction |
| AND | Bitwise AND |
| OR | Bitwise OR |
| XOR | Bitwise XOR |
| NOT | Bitwise NOT |
| JMP | Unconditional jump |
| JZ | Jump if Zero flag is set |
| HALT | Stop program execution |

## Project Structure

```text
NetShield-CPU-Architecture-Simulator/
│
├── src/
│   ├── main.c
│   ├── cpu.c
│   └── netshield_arch.h
│
├── docs/
│   ├── Project_Report.docx
│   └── Presentation.pptx
│
├── README.md
├── VERSION.txt
└── run_windows.bat
```

## Getting Started

### Requirements

- Windows 10/11 or a compatible C development environment
- GCC Compiler (MinGW-w64 recommended)
- Visual Studio Code (optional)

### Run the Project

**Option 1: Using the Windows Batch File**

1. Download or clone the repository.
2. Open the project folder.
3. Double-click `run_windows.bat`.
4. Follow the instructions displayed in the console.

**Option 2: Using GCC**

Open the terminal inside the project directory and compile:

```bash
gcc src/main.c src/cpu.c -o netshield_arch.exe
```

Run the executable:

```bash
./netshield_arch.exe
```

On Windows Command Prompt, use:

```cmd
netshield_arch.exe
```

## Demonstration

The built-in demonstration program illustrates arithmetic operations and memory access.

### Demo Instruction Sequence

```text
LDI 12
ADD 7
STORE 20
LDI 0
LOAD 20
SUB 4
HALT
```

### Expected Results

| Operation | Expected Value |
|---|---:|
| Initial ACC | 12 |
| After ADD 7 | 19 |
| Memory[20] after STORE | 19 |
| After LOAD 20 | 19 |
| Final ACC after SUB 4 | 15 |

**Expected Final Accumulator Value: 15**

## Testing Scenarios

### 1. ALU Test

- Input: 200 + 100
- Expected 8-bit result: 44
- Expected Carry Flag: 1

### 2. Cache Test

- Read memory address 20 for the first time: Cache Miss
- Read memory address 20 again: Cache Hit

These are expected demonstration outcomes; actual results should be verified by running the simulator.

## Learning Outcomes

This project demonstrates practical understanding of:

- CPU organization and architecture
- Register operations
- Arithmetic and logical computation
- Instruction execution cycle
- Memory addressing
- Cache mapping and cache hit/miss behavior
- Low-level programming using C
- Basic processor simulation

## Current Limitations

- The simulator models an educational abstraction rather than a real hardware processor.
- Each instruction is counted as one simulated cycle.
- R0–R3 are displayed, but the current instruction set does not directly target these registers.
- The cache and memory model are simplified for learning purposes.

## Future Improvements

- Expand the instruction set.
- Add general-purpose register operations.
- Implement more advanced cache configurations.
- Introduce detailed cycle-level simulation.
- Develop a graphical user interface.
- Add more interactive debugging and visualization features.

## Documentation

The `docs/` directory contains the project documentation and presentation materials.

- Project Report
- Project Presentation

## Author

**Nayon Dhali**  
B.Sc. in Computer Science and Engineering  
Green University of Bangladesh

GitHub: [@nayondhali](https://github.com/nayondhali)

---

*NETSHIELD — Exploring the Fundamentals of CPU Architecture Through C Programming.*
