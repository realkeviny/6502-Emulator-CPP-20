# C++ Attributes

### Zero-Cost Abstraction: `[[no_unique_address]]` (C++20)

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

# `std::optional` as a Function Parameter

- **Purpose**: Expresses an optional parameter directly in the function signature without magic sentinel values (e.g., `-1`, `0x0000`), extra `bool` flags, or nullable raw pointers for simple value types.
- **Defaulting**: Pair with `= std::nullopt` so callers can omit the argument, pass `std::nullopt` explicitly, or pass a `T` value directly via implicit conversion.

- **Passing Convention**:  
  - Small types / views (`Word`, `int`, `std::string_view`): pass by value (`std::optional<T>`).
  - Larger types (`std::string`, `std::vector`): pass by `const std::optional<T>&`.

```cpp
void init_pc(std::optional<Word> start_addr = std::nullopt) 
{    
	PC = start_addr ? *start_addr : read_reset_vector(); 
} 
// Call sites 
init_pc();              // omitted -> defaults to std::nullopt 
init_pc(std::nullopt);  // explicitly absent 
init_pc(0x1000);        // implicitly converted to std::optional<Word>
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
module cpu; // Correct: binds to the primary module

module cpu:memory; //Duplicate partition identifier
```

### Why `module cpu:memory;` Breaks in `.cpp`

In C++20, partition names must be unique within a module. Since `Memory.ixx` already took `:memory` as an interface partition (`export module cpu:memory;`), writing `module cpu:memory;` in `MemoryImpl.cpp` backs the compiler into a dead end:

1. **Duplicate name**: You cannot have two partitions named `:memory` in module `cpu`.

# A So-called "Innovation"

## Building C++23 Modules (`import std;`) with Scoop LLVM (`clang-cl`), MSVC STL, CMake, and Conan 2 

A practical, reproducible setup guide for cross-compiling a modular C++23 project on Windows using **Scoop-installed LLVM (`clang-cl`)** against **MSVC STL**, managed with **Conan 2**, **CMake**, **Ninja Multi-Config**, and **GNU Make**—without relying on Visual Studio's MSBuild `ClangCl` integration or PowerShell.

> **Status note:** This workflow combines documented behavior from CMake, Conan 2, and LLVM with real-world testing on the stack below. At the time of writing (December 2026), CMake's official `import std;` matrix lists Clang with `libc++`/`libstdc++` and MSVC `14.36+` separately rather than explicitly calling out `clang-cl` + MSVC STL—though it works in practice under Ninja Multi-Config once header units are avoided.

---

## Tested Toolchain

| Component       | Tested / Target Version                 | Notes                                                        |
| :-------------- | :-------------------------------------- | :----------------------------------------------------------- |
| OS              | Windows 11 (x64)                        | Run commands inside **Developer Command Prompt for VS (`cmd.exe`)** |
| MSVC / STL      | Visual Studio 2026 (`MSVC 14.52.37025`) | Provides Windows SDK, MSVC ABI/CRT, and `modules\std.ixx`    |
| Clang           | LLVM `23.1.7` (via Scoop)               | Minimum `19.1+` recommended for module scanning              |
| CMake           | `4.5+`                                  | Required for `import std;` support (see constraints below)   |
| Generator       | Ninja (`Ninja Multi-Config`)            | Lets `Debug` and `Release` coexist in one build directory    |
| Package Manager | Conan `2.x`                             | Handles dependencies (e.g., Catch2) with ABI-isolated builds |
| Task Runner     | GNU Make                                | Optional convenience wrapper around Conan, CMake, and Ninja  |

### Visual Studio Installer Components — What You Actually Need

- **Required:** *Desktop development with C++* (MSVC toolset + Windows SDK). Modern MSVC toolsets typically include `modules\std.ixx` and `std.compat.ixx` out of the box—check with `dir "%VCToolsInstallDir%\modules"`.
- **Usually NOT required for this workflow:**
  - *C++ Clang compiler for Windows* (redundant if you install LLVM via Scoop).
  - *MSBuild support for LLVM (clang-cl) toolset* (only needed for `.vcxproj` / MSBuild projects, not Ninja).
  - *C++ Modules for v14x build tools* (typically only relevant when using MSVC `cl.exe` with STL header units or older MSVC-specific modules such as `std.core`).

---

## Key Design Constraints

1. **Use `Ninja Multi-Config`, not the Visual Studio generator (`-T ClangCL`).**
   - CMake 4.4 added C++20 named-module scanning for `clang-cl` (`19.1+`), explicitly excluding Visual Studio generators (`ClangCl`).
   - CMake 4.5's `import std;` support is limited to Ninja generators (`Ninja` / `Ninja Multi-Config`), as VS generators do not support building BMIs for `IMPORTED` targets.
2. **Keep MSVC and `clang-cl` build directories separate.**
   - Do not mix Conan-generated toolchains, `.obj`/`.bmi` artifacts, or compiled dependencies (e.g., Catch2) between `cl.exe` and `clang-cl`. Use `build/` for MSVC and `build-clang/` for `clang-cl`.
3. **Avoid implicit STL header units (`import <header>;`).**
   - MSVC may accept unmapped `import <optional>;` statements, while `clang-scan-deps` (P1689 scanning) fails unless explicit header-unit mappings are provided.

## Step-by-Step Setup

### 1. Open Developer Command Prompt for VS and Verify Tools

All commands below assume `cmd.exe` (Use Developer Command Prompt for VS if not working), which sets `INCLUDE`, `LIB`, and `%VCToolsVersion%` for `clang-cl` automatically (if you use Git Bash, launch it from Developer Command Prompt or invoke `vcvars64.bat`).

```bat
where clang-cl ninja conan cmake make
echo %VCToolsVersion%
clang-cl --version
cmake --version
```

Verify that:

- `clang-cl` resolves to your Scoop directory (e.g., `...\scoop\apps\llvm\current\bin\clang-cl.exe`).
- `%VCToolsVersion%` prints a concrete version string rather than the literal variable name.

---

### 2. Configure Conan 2 for `clang-cl` + MSVC ABI

Conan 2 does not define a separate `clang-cl` compiler name by default. Instead, use `compiler=clang` paired with Windows `runtime` settings (MSVC ABI) and `tools.build:compiler_executables`.

> **Conan 2 CLI note:** Conan 1's `conan profile new` and `conan profile update` commands were removed in Conan 2. Use one of the two options below.

#### Option A: Named Conan Profile (Reusable Across Projects)

Create a file with **no file extension** named `clang-cl` inside your Conan profiles directory:

```bat
conan config home
conan profile detect --name=clang-cl --force
conan profile path clang-cl
```

Open the printed path and edit it to look like this (UTF-8 without BOM):

```ini
[settings]
os=Windows
arch=x86_64
compiler=clang
# Match the major version reported by `clang-cl --version`
compiler.version=23
# dynamic (/MD, /MDd) or static (/MT, /MTd)
compiler.runtime=dynamic
# Check valid values in `<conan_home>\settings.yml` rather than guessing(You better search online, for it's not that simple to grasp the value inside!)
# v145 if VS 2026
compiler.runtime_version=v144
compiler.cppstd=23
build_type=Debug

[conf]
tools.cmake.cmaketoolchain:generator=Ninja Multi-Config
tools.build:compiler_executables={"c": "clang-cl", "cpp": "clang-cl"}
```

##### Profile Settings Reference

| Key                                    | Purpose                                                      |
| :------------------------------------- | :----------------------------------------------------------- |
| `compiler=clang`                       | Selects the Clang compiler family (part of package ID).      |
| `compiler.version`                     | Major version of `clang-cl`; must match an entry in Conan's `settings.yml`. |
| `compiler.runtime`                     | MSVC CRT linkage mode (`dynamic` vs `static`) instead of Linux's `compiler.libcxx`. |
| `compiler.runtime_version`             | MSVC toolset ABI tag (`v143`, `v144`, etc.). Check `settings.yml` under your `conan config home` and match your installed toolset; omit if your Conan version treats it as optional and you prefer default mapping. |
| `compiler.runtime_type`                | Controls `Debug` (`/MDd`) vs `Release` (`/MD`) CRT. If omitted in a clean profile, Conan typically aligns it with `build_type`. |
| `compiler.cppstd`                      | C++ standard used when building dependencies from source.    |
| `tools.cmake.cmaketoolchain:generator` | Prevents Conan from defaulting to a Visual Studio generator on Windows. |
| `tools.build:compiler_executables`     | Forces C/C++ dependency builds (`--build=missing`) to use `clang-cl` instead of falling back to `cl.exe` or GCC-style `clang.exe`. |

Verify the profile parses cleanly:

```bat
conan profile list
conan profile show -pr=clang-cl
```

*(Note: `conan profile show` takes `-pr=<name>`, not a bare positional name.)*

To keep the profile version-controlled inside your repo instead of your user home directory, commit it to `profiles/clang-cl` and point `Makefile` to `../profiles/clang-cl` (since `conan install` runs inside `build-clang/`). You can also sync shared configs via `conan config install`.

#### Option B: Profile-less CLI Overrides (Self-Contained in `Makefile`)

If you prefer not to create a separate profile file, pass overrides directly on top of your `default` profile:

```makefile
CLANG_VERSION     ?= 23
# Single valid value from settings.yml (e.g., v144 or v145)
CLANG_RUNTIME_VER ?= v144
CMAKE_GEN         ?= Ninja Multi-Config

CLANG_CONAN_FLAGS = \
	-s compiler=clang \
	-s compiler.version=$(CLANG_VERSION) \
	-s compiler.runtime=dynamic \
	-s compiler.runtime_version=$(CLANG_RUNTIME_VER) \
	-s compiler.cppstd=23 \
	-c "tools.cmake.cmaketoolchain:generator=$(CMAKE_GEN)" \
	-c "tools.build:compiler_executables={'c': 'clang-cl', 'cpp': 'clang-cl'}"
```

> **Important:** When overriding an auto-detected MSVC `default` profile on the CLI, explicitly pass **`-s compiler.runtime_type=Debug`** for Debug installs and **`-s compiler.runtime_type=Release`** for Release installs. Auto-detected MSVC defaults often hardcode `compiler.runtime_type=Release`, which causes `/MD` vs `/MDd` mismatches if you only override `build_type`.

### 3. Add Isolated `clang-cl` Targets to `Makefile`

Make sure recipe lines are indented with **hard Tabs** (not spaces), and avoid trailing inline `# comments` on variable assignment lines.

```makefile
CLANG_BUILD_DIR ?= build-clang
CLANG_PROFILE   ?= clang-cl
CMAKE_GEN       ?= Ninja Multi-Config

.PHONY: prepare dependency conan_d conan_r clean \
	prepare_clang conan_clang_d conan_clang_r conan_clang_all \
	cmake_clang build_clang_d build_clang_r clean_clang clean_all

# --- Original targets (MSVC / default) ---
prepare:
	cmake -E rm -rf build
	cmake -E make_directory build

clean:
	cmake -E rm -rf build

dependency:
	cd build && cmake .. --graphviz=graph.dot && dot -Tpng graph.dot -o graphimage.png

conan_d: prepare
	cd build && conan install .. -s build_type=Debug -s compiler.cppstd=23 --output-folder=. --build=missing

conan_r: prepare
	cd build && conan install .. -s build_type=Release -s compiler.cppstd=23 --output-folder=. --build=missing

# --- Clang (clang-cl) + Ninja Multi-Config ---
prepare_clang:
	cmake -E rm -rf $(CLANG_BUILD_DIR)
	cmake -E make_directory $(CLANG_BUILD_DIR)

clean_clang:
	cmake -E rm -rf $(CLANG_BUILD_DIR)

clean_all: clean clean_clang

conan_clang_d: prepare_clang
	cd $(CLANG_BUILD_DIR) && conan install .. -pr=$(CLANG_PROFILE) -s build_type=Debug -s compiler.cppstd=23 --output-folder=. --build=missing

conan_clang_r: prepare_clang
	cd $(CLANG_BUILD_DIR) && conan install .. -pr=$(CLANG_PROFILE) -s build_type=Release -s compiler.cppstd=23 --output-folder=. --build=missing

conan_clang_all: prepare_clang
	cd $(CLANG_BUILD_DIR) && conan install .. -pr=$(CLANG_PROFILE) -s build_type=Debug -s compiler.cppstd=23 --output-folder=. --build=missing
	cd $(CLANG_BUILD_DIR) && conan install .. -pr=$(CLANG_PROFILE) -s build_type=Release -s compiler.cppstd=23 --output-folder=. --build=missing

cmake_clang:
	cd $(CLANG_BUILD_DIR) && cmake .. -G "$(CMAKE_GEN)" -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl -DCMAKE_TOOLCHAIN_FILE=conan_toolchain.cmake

build_clang_d:
	cmake --build $(CLANG_BUILD_DIR) --config Debug

build_clang_r:
	cmake --build $(CLANG_BUILD_DIR) --config Release
```

> **GNU Make quirk:** Listing targets after `.PHONY:` does **not** run them when you type bare `make`. `.PHONY` only marks names as action targets rather than files. Without `.DEFAULT_GOAL`, bare `make` executes the first non-dot target in the file (which here would wipe `build/` via `prepare`). Use `make -n` to dry-run any target before executing.

*(If you chose Option B above, replace `-pr=$(CLANG_PROFILE)` in `conan_clang_*` with `$(CLANG_CONAN_FLAGS)`. If you do not use Conan at all, drop `-DCMAKE_TOOLCHAIN_FILE=conan_toolchain.cmake` from `cmake_clang`.)*

### 4. Build and Run Tests

Run every command below from the repository root (the folder containing `Makefile`).

First-time setup or dependency changes (**Debug**), run the four steps in order:

```bat
make prepare_clang
make conan_clang_d
make cmake_clang
make build_clang_d
```

*(You can also chain them on one line without `-j`: `make prepare_clang conan_clang_d cmake_clang build_clang_d`.)*

For **Release** only:

```bat
make prepare_clang
make conan_clang_r
make cmake_clang
make build_clang_r
```

For **both Debug and Release** in `build-clang\`, use `conan_clang_all` instead of calling `conan_clang_d` and `conan_clang_r` back-to-back (both depend on `prepare_clang`, which wipes `build-clang\`):

```bat
make prepare_clang
make conan_clang_all
make cmake_clang
make build_clang_d
make build_clang_r
```

Incremental rebuilds after editing C++ source files:

```bat
make build_clang_d
```

*(Use `make build_clang_r` for Release.)*

**Run tests** (if registered with CTest):

- Debug:

  ```bat
  ctest --test-dir build-clang -C Debug --output-on-failure
  ```

- Release:

  ```bat
  ctest --test-dir build-clang -C Release --output-on-failure
  ```

**Confirm success:**

- CMake identifies the compiler as `Clang ... with MSVC-like command-line`.
- `build-clang\` contains `build.ninja` / `build-Debug.ninja` (no `.vcxproj` files).
- Ninja compiles MSVC's `std.ixx` into a `.bmi` artifact and links the executables cleanly.

## Common Issues & Fixes

#### 1. `header file <...> cannot be imported because it is not known to be a header unit`

```text
error: header file <optional> (...) cannot be imported because it is not known to be a header unit
```

Scan the repository for leftover header-unit imports:

```bat
git grep -n "import <"
```

Remove standard-library `import <...>;` statements and rely on `import std;` (or `import std.compat;` if you need global-namespace C library symbols).

## Appendix: Using Scoop LLVM in MSBuild (Non-Module `.vcxproj` Projects)

Scoop's `llvm` package exposes `PATH`, `LIBCLANG_PATH`, and `LLVM_LIB_DIR`, but does **not** set the `LLVMInstallDir` and `LLVMToolsVersion` properties that MSBuild checks when looking for an external LLVM installation. For traditional (non-module) `.vcxproj` projects where you want to use Visual Studio's *MSBuild support for LLVM (`clang-cl`) toolset*, check the subfolder name under `%USERPROFILE%\scoop\apps\llvm\current\lib\clang\` and add a `Directory.Build.props` next to your solution:

```xml
<Project>
  <PropertyGroup>
    <LLVMInstallDir>$(USERPROFILE)\scoop\apps\llvm\current</LLVMInstallDir>
    <LLVMToolsVersion>23</LLVMToolsVersion>
  </PropertyGroup>
</Project>
```

Adjust `LLVMInstallDir` if your Scoop root is on a different drive, and match `LLVMToolsVersion` to the actual directory name inside `lib\clang\`.

## References

- **CMake `cmake-cxxmodules(7)` Manual** (documents `clang-cl` scanning in 4.4 and Ninja-only `import std;` in 4.5): [cmake.org/cmake/help/latest/manual/cmake-cxxmodules.7.html](https://cmake.org/cmake/help/latest/manual/cmake-cxxmodules.7.html)
- **Microsoft Developer Community Reports** (confirming `cl` + `clang-cl` compilation on `VS 2026 18.12.1`, `MSVC 14.52.37025`, `CMake 4.5.0`, `Ninja Multi-Config`, C++23 `import std;`, plus IntelliSense caveats):
  - [CMake IntelliSense leaves stale IFCs after preset switch (11191382)](https://developercommunity.microsoft.com/t/11191382)
  - [C++23 ranges via `import std;` IntelliSense errors (11191334)](https://developercommunity.microsoft.com/t/11191334)
  - [Module partition `export` block E0169 false positive (11191340)](https://developercommunity.microsoft.com/t/11191340)
- **Conan 2 Documentation:** `settings.yml`, `CMakeToolchain`, `conan profile`, and `conan config install`.

# Notes

When I try to get something to work, I write a bit of inline code, which would be loaded from disk.

### `union` Memory Layout 

* **Same memory, different views:** Every member starts at the **exact same address** and shares the **exact same bytes**. Changing one changes the others because they are literally the same piece of memory.
* **Size = largest member:** Unlike a `struct` (which adds all members together), a `union` is only as big as its **biggest member**.
* **Why it's useful (6502 example):** You can read/write a single byte as a whole (`CPS = 0`) OR flip one bit at a time (`Bit.Z = 1`). The compiler handles the bitmasks behind the scenes—zero extra memory or runtime cost.
* **One catch:** Exact bit/byte order depends on your CPU and compiler (on x86/ARM with MSVC, Clang, and GCC, bit-fields pack from **Bit 0 to Bit 7**).

