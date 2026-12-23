import cpu;
import <optional>;
#include "catch2/catch_test_macros.hpp"

using MOS6502::Byte;
using MOS6502::CPU;
using MOS6502::Memory;
using MOS6502::Word;

/**
 * @class M6502StoreRegisterTests
 * @brief Fluent test harness and static test suite for MOS 6502 memory store instructions (STA, STX, STY).
 *
 * @par Pattern 1: Parameterized Static Helper (Standard Addressing Modes)
 * @code
 * TEST_CASE("<INSTRUCTION_NAME> <SCENARIO_DESCRIPTION>", "[<TAG>]")
 * {
 *     // Invokes pre-packaged store instruction test suites across addressing modes;
 *     // automatically validates cycles, written memory values, and untouched register/flag invariants.
 *     M6502StoreRegisterTests::<TEST_HELPER_METHOD><[&CPU::<OFFSET_REGISTER>,] &CPU::<VALUE_REGISTER>>(
 *         CPU::<OPCODE>
 *     );
 * }
 * @endcode
 *
 * @par Pattern 2: Fluent Chaining Pattern (Custom & Boundary Scenarios)
 * @code
 * TEST_CASE("<INSTRUCTION_NAME> <SCENARIO_DESCRIPTION>", "[<TAG>]")
 * {
 *     M6502StoreRegisterTests{}
 *         // 1. [Pre-Conditions] Configure source and index registers (optional)
 *         //    Updates both MyCPU and baseline ModelCPU so register preservation can be verified.
 *         [.SetRegister(&CPU::<REGISTER>, <INITIAL_VALUE>)]...
 *
 *         // 2. [Data Space] Pre-populate target memory cells or indirect vectors (optional)
 *         //    Initializes destination addresses (e.g., to 0x00) or Zero Page pointer tables.
 *         [.Store(<TARGET_ADDRESS>, <BYTE_VALUE>)]...
 *
 *         // 3. [Code Stream] Stream executable machine code into PC (starts at 0xFFFC)
 *         //    Accepts arbitrary byte sequences: Opcode + Operands (1-2 bytes)
 *         //    or contiguous multi-instruction blocks.
 *         .LoadProgram({<OPCODE> [, <OPERAND_BYTES>...]})
 *
 *         // 4. [Execution & Invariants] Step cycles, assert memory mutation, and verify untouched state
 *         //    Validates cycle count, target memory byte, and asserts A, X, Y,
 *         //    and all status flags (C, B, D, I, V, Z, N) remain untouched.
 *         .VerifyStates(<REQUESTED_CYCLES>, <TARGET_ADDRESS>, <EXPECTED_VALUE>, <EXPECTED_CYCLES>);
 * }
 * @endcode
 */

class M6502StoreRegisterTests
{
    Memory bar;
    CPU MyCPU;
    CPU ModelCPU;
    Word PC{0xFFFC};

public:
    M6502StoreRegisterTests()
    {
        MyCPU.Reset(bar);
        ModelCPU = MyCPU;
    }

    M6502StoreRegisterTests &SetRegister(MOS6502::Byte MOS6502::CPU::*RegisterToTest, MOS6502::Byte Value)
    {
        MyCPU.*RegisterToTest = Value;
        ModelCPU.*RegisterToTest = Value;
        return *this;
    }

    M6502StoreRegisterTests &Store(MOS6502::Word Address, MOS6502::Byte Value)
    {
        bar[Address] = Value;
        return *this;
    }

    // Add Program in
    M6502StoreRegisterTests &LoadProgram(std::initializer_list<MOS6502::Byte> OpCodes)
    {
        for (auto code : OpCodes)
        {
            bar[PC++] = code;
        }
        return *this;
    }

    void VerifyStates(std::int32_t RequestedCycles, MOS6502::Word Address, MOS6502::Byte Value,
                      std::int32_t ExpectedCycles)
    {
        std::int32_t ActualCycles{MyCPU.Execute(RequestedCycles, bar)};
        REQUIRE(ActualCycles == ExpectedCycles);
        REQUIRE(bar[Address] == Value);

        REQUIRE(MyCPU.A == ModelCPU.A);
        REQUIRE(MyCPU.X == ModelCPU.X);
        REQUIRE(MyCPU.Y == ModelCPU.Y);
        REQUIRE(MyCPU.Flag.C == ModelCPU.Flag.C);
        REQUIRE(MyCPU.Flag.B == ModelCPU.Flag.B);
        REQUIRE(MyCPU.Flag.D == ModelCPU.Flag.D);
        REQUIRE(MyCPU.Flag.I == ModelCPU.Flag.I);
        REQUIRE(MyCPU.Flag.V == ModelCPU.Flag.V);
        REQUIRE(MyCPU.Flag.Z == ModelCPU.Flag.Z);
        REQUIRE(MyCPU.Flag.N == ModelCPU.Flag.N);
    }

    template <auto ValueRegister>
    static void TestStoreMemoryZeroPage(MOS6502::Byte OpcodeToTest)
    {
        M6502StoreRegisterTests{}
            .SetRegister(ValueRegister, 0x2F)
            .LoadProgram({OpcodeToTest, 0x32})
            .Store(0x32, 0x00)
            .VerifyStates(3, 0x32, 0x2F, 3);
    }

    template <auto ValueRegister>
    static void TestStoreMemoryAbsolute(MOS6502::Byte OpcodeToTest)
    {
        M6502StoreRegisterTests{}
            .SetRegister(ValueRegister, 0x2F)
            .LoadProgram({OpcodeToTest, 0x33, 0x22})
            .Store(0x2233, 0x00)
            .VerifyStates(4, 0x2233, 0x2F, 4);
    }

    template <auto OffsetRegister, auto ValueRegister>
    static void TestStoreMemoryZeroPageOffset(MOS6502::Byte OpcodeToTest)
    {
        M6502StoreRegisterTests{}
            .SetRegister(OffsetRegister, 0x0F)
            .SetRegister(ValueRegister, 0x65)
            .LoadProgram({OpcodeToTest, 0x32})
            .Store(0x41, 0x00)
            .VerifyStates(4, 0x41, 0x65, 4);
    }

    template <auto OffsetRegister, auto ValueRegister>
    static void TestStoreMemoryAbsoluteOffset(MOS6502::Byte OpcodeToTest)
    {
        M6502StoreRegisterTests{}
            .SetRegister(OffsetRegister, 0x0F)
            .SetRegister(ValueRegister, 0x39)
            .LoadProgram({OpcodeToTest, 0x33, 0x22})
            .Store(0x2242, 0x00)
            .VerifyStates(5, 0x2242, 0x39, 5);
    }

    template <auto OffsetRegister, auto ValueRegister>
    static void TestSTAIndexedIndirectX(MOS6502::Byte OpcodeToTest)
    {
        M6502StoreRegisterTests{}
            .SetRegister(OffsetRegister, 0x0F)
            .SetRegister(ValueRegister, 0x39)
            .LoadProgram({OpcodeToTest, 0x33})
            .Store(0x42, 0x00)
            .Store(0x43, 0x78)
            .Store(0x7800, 0x00)
            .VerifyStates(6, 0x7800, 0x39, 6);
    }

    template <auto OffsetRegister, auto ValueRegister>
    static void TestSTAIndirectIndexedY(MOS6502::Byte OpcodeToTest)
    {
        M6502StoreRegisterTests{}
            .SetRegister(OffsetRegister, 0x0F)
            .SetRegister(ValueRegister, 0x39)
            .LoadProgram({OpcodeToTest, 0x33})
            .Store(0x33, 0x00)
            .Store(0x34, 0x78)
            .Store(0x7800 + 0x0F, 0x00)
            .VerifyStates(6, 0x7800 + 0x0F, 0x39, 6);
    }
};

TEST_CASE("STA Zero Page Mode", "[STAZRP]")
{
    M6502StoreRegisterTests::TestStoreMemoryZeroPage<&CPU::A>(CPU::INST_STA_ZRP);
}

TEST_CASE("STX Zero Page Mode", "[STXZRP]")
{
    M6502StoreRegisterTests::TestStoreMemoryZeroPage<&CPU::X>(CPU::INST_STX_ZRP);
}

TEST_CASE("STY Zero Page Mode", "[STYZRP]")
{
    M6502StoreRegisterTests::TestStoreMemoryZeroPage<&CPU::Y>(CPU::INST_STY_ZRP);
}

TEST_CASE("STA Absolute Mode", "[STAABS]")
{
    M6502StoreRegisterTests::TestStoreMemoryAbsolute<&CPU::A>(CPU::INST_STA_ABS);
}

TEST_CASE("STX Absolute Mode", "[STXABS]")
{
    M6502StoreRegisterTests::TestStoreMemoryAbsolute<&CPU::X>(CPU::INST_STX_ABS);
}

TEST_CASE("STY Absolute Mode", "[STYABS]")
{
    M6502StoreRegisterTests::TestStoreMemoryAbsolute<&CPU::Y>(CPU::INST_STY_ABS);
}

TEST_CASE("STA Zero Page X Mode", "[STAZRPX]")
{
    M6502StoreRegisterTests::TestStoreMemoryZeroPageOffset<&CPU::X, &CPU::A>(CPU::INST_STA_ZRPX);
}

TEST_CASE("STX Zero Page Y Mode", "[STXZRPY]")
{
    M6502StoreRegisterTests::TestStoreMemoryZeroPageOffset<&CPU::Y, &CPU::X>(CPU::INST_STX_ZRPY);
}

TEST_CASE("STY Zero Page X Mode", "[STYZRPX]")
{
    M6502StoreRegisterTests::TestStoreMemoryZeroPageOffset<&CPU::X, &CPU::Y>(CPU::INST_STY_ZRPX);
}

TEST_CASE("STA Absolute X Mode", "[STAABSX]")
{
    M6502StoreRegisterTests::TestStoreMemoryAbsoluteOffset<&CPU::X, &CPU::A>(CPU::INST_STA_ABSX);
}

TEST_CASE("STA Absolute Y Mode", "[STAABSY]")
{
    M6502StoreRegisterTests::TestStoreMemoryAbsoluteOffset<&CPU::Y, &CPU::A>(CPU::INST_STA_ABSY);
}

TEST_CASE("STA Indexed Indirect X Mode", "[STAINDX]")
{
    M6502StoreRegisterTests::TestSTAIndexedIndirectX<&CPU::X, &CPU::A>(CPU::INST_STA_INDX);
}

TEST_CASE("STA Indirect Indexed Y Mode", "[STAINDY]")
{
    M6502StoreRegisterTests::TestSTAIndirectIndexedY<&CPU::Y, &CPU::A>(CPU::INST_STA_INDY);
}