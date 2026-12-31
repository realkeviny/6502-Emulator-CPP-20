# 6502-Emulator-C++20

A modular MOS 6502 CPU emulator core built with modern C++20 modules and automated unit testing.

## Overview

A modern C++ implementation of the MOS 6502 processor, designed with clean architectural boundaries and test-driven verification.

**Status**: Work in progres - **23 / 56** official instructions (~41%) and **71 / 151** official opcodes (~47%) implemented in the emulator core; disassembler table covers all **151** official opcodes.

## Current Progress

- **Addressing Modes**: Implied, Immediate, Zero Page, Zero Page X, Zero Page Y, Absolute, Absolute X, Absolute Y, Indirect, Indirect Indexed, Indexed Indirect
- **Core Instructions**:
  - **Load Family**: `LDA`, `LDX`, `LDY` (verified with flag mutation logic)
  - **Store Family**: `STA`, `STX`, `STY` (verified across all supported addressing modes with flag preservation)
  - **Control Flow**: `JSR`, `RTS`, `JMP` (verified across Absolute, Indirect, and Implied modes with stack and status flag preservation)
  - **Stack Operations**: `TSX`, `TXS`, `PHA`, `PHP`, `PLA`, `PLP` (verified for register/stack transfers, stack pointer movement, and status flag behavior)
  - **Logical Operations**: `AND`, `EOR`, `ORA`, `BIT` (verified across supported addressing modes, including Zero Page and Absolute BIT)
  - **Register Transfers**: `TAX`, `TAY`, `TXA`, `TYA` (verified for register writes, `N`/`Z` flag updates, and unrelated flag preservation)
  - **Increment / Decrement**: `INC`, `DEC`, `INX`, `INY`, `DEX`, `DEY` (verified across supported addressing modes with `N`/`Z` flag updates and unrelated flag preservation)
- **Disassembler (`disassembler` module)**:  
  - Table-driven, linear-sweep decoder covering all **151 official MOS 6502 opcodes** across all **13 official addressing modes** (adds `Accumulator` and `Relative` branch target resolution)  
  - `consteval`-initialized `OPCODE_TABLE` with mode-derived instruction lengths and compile-time `static_assert` integrity check  
  - Safe decoding interface using `std::span<const std::uint8_t>`, `std::expected<Result, Errors>` (`BufferTooShort`, `UnknownOpcode`), and `std::format`

- **Architecture & Testing**:
  - Union-backed Processor Status (`CPS`) representation and hardware stack operations (`$0100–$01FF`)
  - Doxygen-documented Catch2 fluent test harnesses (`Load`, `Store`, `Jump & Call`, `Stack Operations`, `Logical Operations`, and `Increment & Decrement` suites)

## Build

### Option 1: CPM / FetchContent

**Requirements**:

- A compiler supporting the latest C++ standards (C++20 / C++23)
- CMake (3.28+)

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

### Option 2: Conan 2

**Requirements**:

- Python (3.8+)
- A compiler supporting the latest C++ standards
- CMake (3.28+)
- Make

```bash
make conan_d   # for Debug build
# or: make conan_r for Release build

cd build
cmake ..
cmake --build .
```

**Tip**: For users who prefer storing Conan profiles and packages outside the system drive:

```powershell
[System.Environment]::SetEnvironmentVariable('CONAN_HOME', '..Place You Like..', 'User')
```

## Documentation

See `Notes.md` for technical design notes and execution logic details.
