# C++ Attributes

### 1. Zero-Cost Abstraction: `[[no_unique_address]]` (C++20)

- **Purpose**: Informs the compiler that an empty struct/class member does not require a distinct memory address, optimizing its storage footprint to 0 bytes (Empty Base Optimization / EBO).
- **Use Case**: Injecting stateless loggers, custom memory allocators, or tag dispatchers into CPU structures.

```c++
struct NullLogger {}; // Empty type

struct CPU {
    [[no_unique_address]] NullLogger logger; // Occupies 0 bytes
    uint16_t PC;
    uint8_t A;
};
```

# Unit Test

**Test Fixture:** A way of making a test that has some preset data.

For unit testing, if I got a problem, don't fix it immediately, ensure that relevant unit test could fail. Or that's not a good unit test.

# C++20 Modules Standards, Partitioning & Implementation Architecture

### 1. Partition Naming & File Roles 

**Interface Partition (`.ixx`)**:  

```c++
export module cpu:memory;
```

**Implementation Unit (`.cpp`)**:

```c++
module cpu; // Correct: binds to the primary module // 

module cpu:memory; //Duplicate partition identifier
```

### Why `module cpu:memory;` Breaks in `.cpp`

In C++20, partition names must be unique within a module. Since `Memory.ixx` already took `:memory` as an interface partition (`export module cpu:memory;`), writing `module cpu:memory;` in `MemoryImpl.cpp` backs the compiler into a dead end:

1. **Duplicate name**: You cannot have two partitions named `:memory` in module `cpu`.

# Notes

When I try to get something to work, I write a bit of inline code, which would be loaded from disk.

### `union` Memory Layout 

* **Same memory, different views:** Every member starts at the **exact same address** and shares the **exact same bytes**. Changing one changes the others because they are literally the same piece of memory.
* **Size = largest member:** Unlike a `struct` (which adds all members together), a `union` is only as big as its **biggest member**.
* **Why it's useful (6502 example):** You can read/write a single byte as a whole (`CPS = 0`) OR flip one bit at a time (`Bit.Z = 1`). The compiler handles the bitmasks behind the scenes—zero extra memory or runtime cost.
* **One catch:** Exact bit/byte order depends on your CPU and compiler (on x86/ARM with MSVC, Clang, and GCC, bit-fields pack from **Bit 0 to Bit 7**).