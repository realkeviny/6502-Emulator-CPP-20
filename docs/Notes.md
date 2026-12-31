# Host Architecture & System Philosophy

- **Host Memory Allocation** The emulator allocates no heap memory; the entire 64 KB RAM is allocated statically on the host machine's stack.
- **Hardware Interfacing Principle** The CPU reads and writes its internal registers and memory autonomously. However, without I/O, I will never be able to see any output from this CPU. Interfacing with peripherals is what brings the hardware to life.
- **System Dependency** The 6502 **cannot operate without memory**. To execute any instructions, the CPU minimum requirements include:
  - **Zero Page (`$0000 - $00FF`):** Most core instructions directly rely on it for operands and addressing.
  - **Stack Pointer (SP):** Must point to a valid memory region to handle stack operations and execution context.
  - **Stack Memory (`$0100 - $01FF`):** Physical memory area required by the **Stack Pointer (SP)** to execute subroutine calls (`JSR`) and stack operations.
  - **Program & User RAM (`$0200+`):** Additional memory required to load actual code and user data.

---

# Architecture(As a little-endian)

- **Register:** A small, high-speed memory storage area directly accessible by the processor.
- **Zero Page(`$0000 - $00FF`):** The first 256 bytes of memory.
  - Special addressing modes across most instructions allow accessing this page **one cycle faster** than elsewhere.
  - Functions effectively as a set of additional general-purpose registers to minimize clock cycle consumption.
- **Stack Memory:** The second 256 bytes of memory reserved for hardware stack operations.
- **Reserved Memory Addresses:**
  - **Reset Vector:** The hardcoded memory location read by the CPU upon startup or hard reset.
- **Memory-Mapped I/O:**
  - Hardware devices are mapped to memory regions to exchange data.
  - Certain bits in the 64 KB RAM are reserved for hardware and not accessible for general memory.

---

# Registers

- **Program Counter (PC):**
  - A pointer pointing to the next instruction to be fetched.
- **Stack Pointer (SP):**
  - The address of the current part of the stack being used.
  - **Stack:** A reusable memory region where data is dynamically pushed and popped during execution.
- **Processor Status:**
  - A single byte containing individual flags set depending on instruction outcomes or hardware events (e.g., IRQ - Interrupt Request).

---

# Mechanisms

## Reset Mechanism

The CPU requires a deterministic hardware mechanism to reset itself into a known valid state upon booting or hard reset.

- **Implementation:**
  1. Locate the hardcoded Reset Vector at memory address `$FFFC`.
  2. Jump to this target address to begin executing the kernel/boot routine in ROM.

## Executing Instructions

1. Needed Info:
   - CPU Clock: On every clock tick, the CPU can either fetch one byte from memory or execute an instruction.
2. Implementation
   - (1) Pass in `Memory` (where instructions and data reside) and the requested execution cycle count(for I may want CPU to execute a certain number of instructions/stop while other things are happening).
   - (2) Run an execution loop, decrementing the cycle counter until no cycles remain, then return.
   - (3) Fetch the next instruction byte (Opcode) from memory via `FetchByte()`.
   - (4) `switch` on the fetched Opcode.
   - (5) Do the operation stated on the instruction.

## Fetching Instructions

Fetch the next thing that is pointed to by the program counter.

1. Needed info:
   Number of cycles, memory.
2. Implementation
   - Read a byte from memory at the address stored in PC.
   - Increment the program counter (`PC++`) (every time I fetch, the program counter moves to the next step).
   - Decrement the CPU cycle count by 1.
   - Return the fetched byte.

---

# Load And Store Operations

## LDA(Load Accumulator):

Take a byte of data, and put it into the accumulator.

**Flag Set:** ZERO and NEGATIVE as appropriate.

- **Addressing Mode:** The mechanism used by an instruction to locate its operand in memory(Different ways to call an instruction).
- **Opcode:** The single-byte machine code fetched from memory that identifies the instruction(The code that the machine actually reads).
- **Length in Bytes:** How many bytes the total instruction needs to take up (e.g., LDA Immediate takes 2 bytes: 1 for the Opcode, 1 for the immediate data).

### Addressing Mode :Immediate

#### Cycle Count (2 Cycles):

The 6502 is an 8-bit processor; each clock cycle can only access the 8-bit data bus once.

**Cycle Breakdown:**

- **Cycle 1:** Read the 1-byte instruction.
- **Cycle 2:** Read the 1-byte immediate value inline from the machine code.

(Immediate: A literal data byte embedded directly in-line within the machine code that I want to load into the accumulator)

### Addressing Mode: Zeropage

The next byte after the opcode is the address in zero page.

**Cycle Breakdown (3 Cycles):**

1. **Cycle 1:** Fetch the Opcode via `FetchByte()`.
2. **Cycle 2:** Fetch the 1-byte Zero Page address stored in machine code.
3. **Cycle 3:** Read the target data byte from the fetched Zero Page address via `ReadByte()`.

**Implementation:**

- **`FetchByte()` vs. `ReadByte()`:**
  - `FetchByte()` reads from memory and increments `PC` (used for fetching instructions/operands from the code stream).
  - `ReadByte()` reads from a target memory address without incrementing `PC` (used for standard memory access).

**Execution Flow:**

1. Fetch the Zero Page target address from memory(`PC++`).
2. Read the byte from the calculated Zero Page address (preserving `PC`).
3. Load the fetched byte into the accumulator (`A`).
4. Update processor status flags (`Z` and `N`).

### Addressing Mode: Zeropage X

The address to be accessed by an instruction is indexed using zero page.

**Implementation:**

- Take the zero page address from the instruction.
- Add the current value of the X register to it.

**Cycles:**

- 1 cycle: Fetch the instruction.
- 1 cycle: Fetch the zeropage address stored in machine code.
- 1 cycle: Add the X value onto the zeropage address.
- 1 cycle: Read the byte.

**Note:** The address calculation wraps around if the sum of the base address and the register exceed $FF.

### Addressing Mode: Absolute X

`memory[base_address + X]` or `base_address[X]`

The CPU takes a full 16-bit base address from the instruction and adds the current value of the **X register** to find the final target address in memory.

#### Page Crossing

A 16-bit address is split into two halves: **Low Byte** and **High Byte**.

**Step 1 (Low Byte Addition):**

- The CPU adds the 8-bit `X` register directly to the **Low Byte**.
- If the result is 255 or less, it stays within the current page. The High Byte is already valid, so the operation completes in **4 cycles**.

**Step 2 (Page Boundary Crossed):**

- If the addition of the X register creates a value bigger than 255, **the target address crosses the page boundary**.
- An internal carry notifies the CPU: *"A value bigger than 255 is created, so I need to go and add it to the high byte, and fix it."*

**Step 3 (The Extra Cycle):**

- Normally, the High Byte doesn't require fixing.
- However, because the address crossed into the next page, the CPU must spend **1 extra clock cycle** just to increment and fix that High Byte before reading the data (total: **5 cycles**).

> **Rule:** If `Low Byte + X > 255`, the CPU needs an extra clock cycle just to fix the high byte.
>
> **Rule:** If adding `X` makes the target address cross a page boundary, the carry notification forces an extra cycle to fix the high byte.

### Addressing Mode: Indexed Indirect (`($nn, X)`)

- **Mental Model:** A pointer table lookup: `*pointer_table[X]`
- **Summary:** The instruction gives a Zero Page base address. Adding `X` points to a 16-bit address (a **Vector**) stored in Zero Page. The CPU reads that Vector to get the final target address (**Effective Address**) in memory.

#### Step-by-Step Execution (Example: `LDA ($02, X)` with `X = 4`)

1. **Step 1: Calculate the Vector (Zero Page pointer)**
   - Add `X` directly to the instruction's Zero Page address:
     `$02 + 4 = $06`
   - The Vector is at `$0006`.
2. **Step 2: Read the Effective Address from the Vector**
   - Read 2 consecutive bytes starting at the Vector address (Little-Endian):
     - Low Byte at `$0006`: e.g., `$00`
     - High Byte at `$0007`: e.g., `$80`
   - Combine them into a full 16-bit address: **`$8000`**.
3. **Step 3: Access the Final Data**
   - The CPU goes to `$8000` and reads the value into the Accumulator (`A`).

### Addressing Mode: Indirect Index (`($nn), Y`)

- **Mental Model:** Pointer offset / array indexing: `ptr[Y]` or `*(ptr + Y)`
- **Summary:** The instruction gives a Zero Page address containing a 16-bit base pointer. The CPU reads this pointer and adds the `Y` register to it to calculate the final effective address.

#### Execution Steps (Example: `LDA ($20), Y` with `Y = $05`)

1. **Fetch Pointer:** The CPU reads a 16-bit address from Zero Page `$20` and `$21` (e.g., `$4000`).
2. **Add Y:** The CPU adds the 8-bit `Y` register to that 16-bit base address:
   `$4000 + $05 = $4005`
3. **Access Target:** The CPU reads the data from `$4005` into the Accumulator.

#### Page Boundary & Timing Rules

- **Base Cycles (Read instructions):** **5 cycles** if within the same page.
- **Page Crossing Penalty:** If adding `Y` makes the target address cross the page boundary (Low Byte + Y > 255), the CPU needs **1 extra cycle** to fix the high byte (total: **6 cycles**).
- **Write instructions (e.g., `STA`):** Always take **6 cycles** regardless of page crossing.

## STA(Store Accumulator)(No Flags affected):

Load memory from accumulator.

**Q: Why don't we need to worry about big endian here?**

```cpp
Word CPU::FetchWord(std::int32_t &NumofCycles, const Memory &Mbar)
{
  Word Data{Mbar[PC]};
  PC++;
  Data |= (Mbar[PC] << 8);
  PC++;
  NumofCycles -= 2;
  return Data;
}
```

Because of the way I write to "Data"—reading **one byte** at a time, shifting it into the right place, and incrementing `PC`—host endianness doesn't matter (bitwise shifts operate on numerical values, not raw memory layout).

Handling big endian is needed if I take 2 bytes out of memory **as a chunk—I would then** have a word encoded in little endian, and then write it into a word on a big-endian host platform.

---

# JSR,RTS,JMP

JSR(Jump to subroutine) and RTS(Return from subroutine) are a matched pair, when I JSR, I then RTS(Pushing and Popping the stack, like the function call stack).

## About Stack

The 6502 supports 256 bytes stack, fixed memory location(0x0100~0x01FF), Page 1, which requires a special 8-bit register.

## About Stack Pointer(Reference: [6502 Instructions](https://www.nesdev.org/obelisk-6502-guide/instructions.html))

Pushing a byte on to the stack causes the value to be stored at the current free location (e.g. $0100,S) and then **the stack pointer is post decremented.**

## Jump to Subroutine(JSR)

No modification on the processor status flags.

Pushes the return address(PC - 1) onto the stack, then sets the program counter to the target memory address.

*Prerequisites:* A usable stack, a 16-bit address.

### Addressing Mode: Absolute

Instructions using absolute address mode contain a full 16-bit address to identify the target location.

**Steps:**

1. Fetches the Word, which is the address that I want to go to.
2. Pushes the return address onto the stack.
3. Moves the program counter to my desired destination, and take another cycle for doing that.

**Implementation:**

1. Read a 16-bit address from memory using `FetchWord()`:
   - Reads the low byte **(LSB)**, then the high byte **(HSB)**, updating `PC` along the way and decrementing execution cycles accordingly.
2. Calculate the return address as the current program counter minus one (`PC - 1`).
3. Push the return address onto the stack **(HSB first, then LSB as `SP` decrements, leaving LSB at `SP + 1` and HSB at `SP + 2`)**.
4. Set the program counter to the subroutine address(**Expect:** The program counter will be at the new address of the subroutine).

**Cycle Summary (6 Cycles):**

- 1 cycle to fetch the Opcode ($20).
- 2 cycles to fetch the 16-bit target address via `FetchWord()`.
- 2 cycles to push the 2-byte return address (`PC - 1`) onto the stack.
- 1 internal cycle to let the PC jump onto the address I want to jump to.

**Expected Effect:** Executes a jump to a subroutine (e.g., $7777), pushing the return address onto the stack before modifying PC to point to the target address.

**Why do I need a stack working correctly:** When I jump around in code, I have the stack pointer, which will push the return address onto the stack, and then when I return from current subroutine, pop it off, so we can know where to go back to.

**Note:** As a Little-Endian processor, **the lower memory address always holds the Least Significant Byte (LSB) and the higher address holds the High Significant Byte (HSB)—both when reading instructions from memory and when storing return addresses on the stack.**

## RTS

No modification on the processor status flags.

Pulls the return address from the stack, "Implied" addressing mode. 6 Cycles.

### Addressing Mode: Implied

Nothing further needed to do.

**Implementation:**

1. Read a word from the stack pointer + 1 which is in memory(Pulls the return address from the stack,**pulls LSB from `SP + 1` and HSB from `SP + 2` in Little-Endian order)**.
2. Increment the stack pointer by 2.
3. Copy the return address + 1 into PC(**Expect:** After return from subroutine, the program counter will be at the instruction afterwards).

**Cycle Breakdown (6 Cycles):**

1. **Cycle 1:** Read the instruction.
2. **Cycle 2 ~ 3:** Pop the value from stack.
3. **Cycle 4:** Change the stack pointer.
4. **Cycle 5 ~ 6:** Take the return address, and copy into program counter.

**Q: Why does the 6502 push `PC - 1` on `JSR` and add `+ 1` on `RTS`?**

- **`JSR` pushes `PC - 1`:** `JSR` is a 3-byte instruction (e.g., at `$0600`, `$0601`, `$0602`, with the next instruction at `$0603`). Because of the order the 6502 reads bytes, when it saves the return address, it pushes `JSR`'s **last byte (`$0602`)** instead of the next instruction (`$0603`).
- **`RTS` adds `+ 1`:** When `RTS` pops `$0602` from the stack, it simply adds **`+ 1`** (`$0602 + 1 = $0603`) so `PC` lands on the actual next instruction.
- Reference: [RTS Trick - NESdev Wiki](https://www.nesdev.org/wiki/RTS_Trick)
- When you call a subroutine using JSR, two things happen:
  - the address of the last byte of the JSR (that is, the next instruction minus 1) is pushed onto the stack
  - the program counter jumps to the subroutine indicated.
  
  When the program encounters an RTS instruction, this happens:
  - an address is popped off the stack.
  - the program counter jumps to this address + 1

**Note:** When I have jumped to a subroutine, and then jumped back, the stack pointer shouldn't have changed(Because I pushed something onto the stack, and the I popped it off), so, the stack pointer should be exactly the same as the stack pointer afterwards.

## JMP

`JMP` just jumps to a new location, and execution stays there without needing to access the stack, so it doesn't require any stack space. Because it shouldn't push onto the stack, just setting the program counter.

**Expectation:**

- **Cycles:** 3 cycles (Absolute Addressing Mode) / 5 cycles (Indirect Addressing Mode).
- **Flags & Stack:** No changes on processor status flags; the stack pointer won't be changed.
- **PC Behavior:** `PC` jumps directly to the target address (or the dereferenced target address in Indirect Mode, e.g., `0x6500`), rather than continuing to the instruction after `JMP`.

### Absolute Mode:

**Implementation:**

1. Read the target address.
2. Set the program counter (`PC`) to the address.

**Cycle Breakdown (3 Cycles):**

1. **Cycle 1:** Read the instruction.
2. **Cycle 2 ~ 3:** Read the address.

### Indirect Mode:

Contains a full 16-bit address that holds the pointer to another address.

- **Abstraction:** The kernel actually has a jump table. Whenever a program calls a kernel method, it doesn't call the method directly—instead, it jumps to the jump table, which then jumps to the actual routine in the kernel. This way, if Commodore releases a new kernel version and moves those routines to different memory locations, existing programs won't break. That mechanism is essentially what a virtual function table (`vtable`) is in C++—just a table of pointers to functions.
- So, the kernel in the Commodore 64 and a C++ class are kind of the same thing: the kernel is like a whole class that even has virtual functions in it.

**Implementation:**

1. Read the initial 16-bit pointer address from memory using `AddrAbs()` (`Word Address = AddrAbs(...)`).
2. Dereference that pointer with `ReadWord()` to fetch the actual target address stored there, overwriting `Address` with the result (`Address = ReadWord(...)` — just like resolving a function pointer in a vtable).
3. Set `PC = Address` to jump to the actual target location.

**Cycle Breakdown (5 Cycles):**

1. **Cycle 1:** Read the byte.
2. **Cycle 2 ~ 3:** Read the address.
3. **Cycle 4 ~ 5:** Read another address.

> **NB (Reference: [6502 Reference](https://www.nesdev.org/obelisk-6502-guide/reference.html#JMP)):**
>
> - **Page Boundary Bug:** An original 6502 does not correctly fetch the target address if the indirect vector falls on a page boundary (e.g., `$xxFF`, where `xx` is any value from `$00` to `$FF`). In this case, it fetches the LSB from `$xxFF` as expected, but takes the MSB from `$xx00`.
> - **Compatibility:** This is fixed in some later chips like the 65SC02, so for compatibility, always ensure the indirect vector is not at the end of a page.
> - **Emulator Note:** This depends on which 6502 variant I want to emulate—if I want to emulate the **6510** that was on the C64, an extra test may be needed.

---

# Stack Operations

## TSX, TXS(Implied)

Transfer stack pointer to X, or from X to stack pointer.

**TSX:** Copies the current contents of the stack register into the X register.

- **Flags Set:** Z N
- **Implementation:** X = SP
- **Cycle Breakdown (2 Cycles):**
  1. **Cycle 1:** Read the Instruction.
  2. **Cycle 2:** Set the X register.

**TXS:** Transfer the X register to the Stack pointer.

- No flags will be set.
- 2 Cycles
- **Implementation:**
  1. Copies the current X register into the stack register.
  2. Consume the Cycle.

## PHA, PLA

Push/Pull accumulator onto/from stack.

**PHA:** Pushes a copy of the accumulator onto the stack.

- **Expectation:** The value of register A is now on the stack (Convert SP to an address via SPToAddress(); since pushing A moves SP down by 1, the pushed value sits at SPToAddress() + 1).
- **Cycle Breakdown (3 Cycles):**
  1. **Cycle 1:** Read the Instruction.
  2. **Cycle 2:** Write the value into the memory.
  3. **Cycle 3:** Decrement the stack pointer.

## PHP, PLP

Push/Pull complete processor status to/from stack.

- **PHP:** Pushes CPS onto the stack (no flags affected).
- **PLP:** Pulls a byte from the stack into CPS, directly restoring.

---

# Logical Operations

AND, ORA, EOR work on A register only.

---

# Bit Test

This instructions is used to test if one or more bits are set in a target memory location. The mask pattern in A is ANDed with the value in memory to set or clear the zero flag, but the result is not kept(**The A register is not affected**). Bits 7 and 6 of the value from memory are copied into the N and V flags.

**Implementation:**

Don't OR like:

```cpp
CPS |= (MemoryValue & 0b11000000);
```

If the processor status already had a 1 inside that flag before, and this is supposed to be 0, then it will keep that 1.

Don't use bitwise NOT (`~`) like:

```cpp
Flag.Z = ~(A & MemoryValue);
```

`~` flips every bit instead of checking for zero (and promotes `Byte` to `int`). For example, `~0xCC` becomes `0xFFFFFF33`—its lowest bit is `1` and the value is still non-zero, so `Flag.Z` gets set to `1` when it should be `0`.

Use logical NOT (`!`) or `== 0` instead:

```cpp
Flag.Z = !(A & MemoryValue); // or ((A & MemoryValue) == 0)
```

---

---

# How 6502(C64 as example) program is produced

1. **C64 `.prg` format:** `[2-byte (a Word) load address (little-endian)]` + `[machine code]`

   The leading 2 bytes tell the loader where in memory to load the rest of the file—that's the entire format.

   ```asm
   * = $1000
   ```

   - **`*`** — Where the first part of the program goes.
   - **`$1000`** — The **load address** in hex (sets where you want the program to live in memory). It becomes the first 2 bytes of the `.prg` file in little-endian: `00 10`.

2. **Commands**

   - **`#`** — **Immediate Addressing Mode**

     e.g. Loads an 8-bit hex value straight into the `A` register (Least Significant Byte stored first).

     ```asm
     lda #$FF
     ```

     Program loads at `4096`.

   - **`$xx`** — **Zero Page Mode** (2 bytes: opcode + 1-byte address in `$0000–$00FF`). - **`$xxxx` / `label`** — **Absolute Mode** (3 bytes: opcode + 2-byte address in **little-endian**, LSB first).

---

# Register Transfer

## TAX, TXA

### TAX

Transfer the content of the `A` register (accumulator) into the `X` register.

## TAY, TYA

### TAY

Transfer the content of the `A` register (accumulator) into the `Y` register.

---

# Increment & Decrement Instructions

## INX

Increment X Register (Add 1 to the `X` register).

**Cycle Breakdown (2 Cycles):**

1. **Cycle 1:** Take the `X` register and increment it.
2. **Cycle 2:** Set the status from the `X` register.

## INY

Increment Y Register (Add 1 to the `Y` register).

**Cycle Breakdown (2 Cycles):**

1. **Cycle 1:** Take the `Y` register and increment it.
2. **Cycle 2:** Set the status from the `Y` register.

## DEX

Decrement X Register (Subtract 1 from the `X` register).

**Cycle Breakdown (2 Cycles):**

1. **Cycle 1:** Take the `X` register and decrement it.
2. **Cycle 2:** Set the status from the `X` register.

## DEY

Decrement Y Register (Subtract 1 from the `Y` register).

**Cycle Breakdown (2 Cycles):**

1. **Cycle 1:** Take the `Y` register and decrement it.
2. **Cycle 2:** Set the status from the `Y` register.

## INC / DEC

Increment/Decrement a memory location.

### DEC (Decrement Memory)

Subtracts one from the value held at a specified memory location, assuming that this is done without affecting the existing registers, and puts the calculated value back into the memory location.

**Implementation (Zero Page Addressing Mode):**

1. Get the Zero Page address.
2. Read a byte from the address.
3. Decrement the value (assume it takes a cycle for the CPU, for it is a math operation).
4. Write back to where it was.
5. Set the relevant flags.

**Implementation (Zero Page X Addressing Mode):**

1. Get the Zero Page address.
2. Add the `X` register to the address (extra cycle for wrap around).
3. Read a byte from the address.
4. Decrement the value (assume it takes a cycle for the CPU, for it is a math operation).
5. Write back to where it was.
6. Set the relevant flags.

**Implementation (Absolute Addressing Mode):**

1. Get the Absolute address.
2. Read a byte from the address.
3. Decrement the value (assume it takes a cycle for the CPU, for it is a math operation).
4. Write back to where it was.
5. Set the relevant flags.

**Implementation (Absolute X Addressing Mode):**

1. Get the Absolute address.
2. Add the `X` register to the address (extra cycle for wrap around).
3. Read a byte from the address.
4. Decrement the value (assume it takes a cycle for the CPU, for it is a math operation).
5. Write back to where it was.
6. Set the relevant flags.

**Cycle Breakdown (7 Cycles):**

- 1 cycle: Read the instruction.
- 2 cycles: Fetch the word.
- 1 cycle: Read the address.
- 1 cycle: Read the byte.
- 1 cycle: Write the byte.
- 1 cycle: Decrement the value.

### INC (Increment Memory)

Adds one to the value held at a specified memory location, assuming that this is done without affecting the existing registers, and puts the calculated value back into the memory location.

**Implementation (Zero Page Addressing Mode):**

1. Get the Zero Page address.
2. Read a byte from the address.
3. Increment the value (assume it takes a cycle for the CPU, for it is a math operation).
4. Write back to where it was.
5. Set the relevant flags.

**Implementation (Zero Page X Addressing Mode):**

1. Get the Zero Page address.
2. Add the `X` register to the address (extra cycle for wrap around).
3. Read a byte from the address.
4. Increment the value (assume it takes a cycle for the CPU, for it is a math operation).
5. Write back to where it was.
6. Set the relevant flags.

**Implementation (Absolute Addressing Mode):**

1. Get the Absolute address.
2. Read a byte from the address.
3. Increment the value (assume it takes a cycle for the CPU, for it is a math operation).
4. Write back to where it was.
5. Set the relevant flags.

**Implementation (Absolute X Addressing Mode):**

1. Get the Absolute address.
2. Add the `X` register to the address (extra cycle for wrap around).
3. Read a byte from the address.
4. Increment the value (assume it takes a cycle for the CPU, for it is a math operation).
5. Write back to where it was.
6. Set the relevant flags.

**Cycle Breakdown (7 Cycles):**

- 1 cycle: Read the instruction.
- 2 cycles: Fetch the word.
- 1 cycle: Read the address.
- 1 cycle: Read the byte.
- 1 cycle: Write the byte.
- 1 cycle: Increment the value.
