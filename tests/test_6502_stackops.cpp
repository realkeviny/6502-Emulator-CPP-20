import cpu;
#include "catch2/catch_test_macros.hpp"

using MOS6502::Byte;
using MOS6502::CPU;
using MOS6502::Memory;
using MOS6502::Word;

/**
 * @class M6502StackOperationTests
 * @brief Fluent test harness and static test suite for MOS 6502 stack manipulation and pointer transfer instructions.
 *
 * @par Pattern 1: Parameterized Static Helper (Standard Stack & Pointer Scenarios)
 * @code
 * TEST_CASE("<INSTRUCTION_NAME> <SCENARIO_DESCRIPTION>", "[<TAG>]")
 * {
 *     // Invokes pre-packaged stack operation test suites (TSX, TXS, PHA, PHP, PLA, PLP);
 *     // automatically validates cycles, register/stack transfers, SP movement, and Z/N or CPS flags.
 *     M6502StackOperationTests::<TEST_HELPER_METHOD>(CPU::<OPCODE>);
 * }
 * @endcode
 *
 * @par Pattern 2: Fluent Chaining Pattern (Custom Stack & Flag Scenarios)
 * @code
 * TEST_CASE("<INSTRUCTION_NAME> <SCENARIO_DESCRIPTION>", "[<TAG>]")
 * {
 *     M6502StackOperationTests{[<CUSTOM_START_PC>]} // Defaults to 0xFFFC if omitted (initializes SP to 0xFF)
 *         // 1. [Pre-Conditions] Configure initial CPU registers and status flags (optional)
 *         //    Accepts 8-bit register member pointers, e.g., &CPU::A, &CPU::X, &CPU::SP, &CPU::CPS
 *         [.SetRegister(&CPU::<REGISTER>, <INITIAL_VALUE>)]...
 *         [.SetFlag(<PRESET_BOOL>)]      // Sets both Flag.Z and Flag.N
 *         [.SetFlagZ(<PRESET_BOOL>)]     // Sets Flag.Z independently
 *         [.SetFlagN(<PRESET_BOOL>)]     // Sets Flag.N independently
 *
 *         // 2. [Stack & Memory] Pre-populate stack page entries (0x0100-0x01FF) or memory bytes (optional)
 *         //    e.g., placing expected bytes at 0x01FF before executing PLA or PLP
 *         [.Store(<TARGET_ADDRESS>, <BYTE_VALUE>)]...
 *
 *         // 3. [Code Stream] Stream executable machine code starting at PC
 *         //    Accepts arbitrary byte sequences: Opcode + Operands (0-2 bytes)
 *         .LoadProgram({<OPCODE> [, <OPERAND_BYTES>...]})
 *
 *         // 4. [Execution & Invariants] Step cycles and assert stack/register state
 *         //    Option A: Stack pointer transfer verification (TSX: checks X == SP and optional Z/N flags)
 *         .VerifyStates(<REQUESTED_CYCLES>, <EXPECTED_CYCLES>[, <EXPECTED_Z>, <EXPECTED_N>]);
 *
 *         //    Option B: TXS verification (checks SP == X and untouched CPS flags)
 *         //    .VerifyTXSStates(<REQUESTED_CYCLES>, <EXPECTED_CYCLES>);
 *
 *         //    Option C: Push-family verification (PHA / PHP: checks stack byte at SP + 1, untouched CPS, and SP)
 *         //    .VerifyPHFamilyStatus(<REQUESTED_CYCLES>, <EXPECTED_VALUE>, <EXPECTED_SP>, <EXPECTED_CYCLES>);
 *
 *         //    Option D: Pull accumulator verification (PLA: checks A, SP, and optional Z/N flag transitions)
 *         //    .VerifyPLAStatus(<REQUESTED_CYCLES>, <EXPECTED_VALUE>, <EXPECTED_SP>, <EXPECTED_CYCLES>);
 *         //    .VerifyPLAZeroStatus(<REQUESTED_CYCLES>, <EXPECTED_VALUE>, <EXPECTED_SP>, <EXPECTED_CYCLES>);
 *         //    .VerifyPLANegativeStatus(<REQUESTED_CYCLES>, <EXPECTED_VALUE>, <EXPECTED_SP>, <EXPECTED_CYCLES>);
 *
 *         //    Option E: Pull processor status verification (PLP: checks restored CPS and SP)
 *         //    .VerifyPLPStatus(<REQUESTED_CYCLES>, <EXPECTED_VALUE>, <EXPECTED_SP>, <EXPECTED_CYCLES>);
 * }
 * @endcode
 */

class M6502StackOperationTests
{
    Memory bar;
    CPU MyCPU;
    CPU ModelCPU;
    Word PC{0xFFFC};

public:
    M6502StackOperationTests(Word customizedPC = 0xFFFC) : PC(customizedPC)
    {
        MyCPU.Reset(bar);
        MyCPU.PC = customizedPC;
        MyCPU.SP = 0xFF;
        ModelCPU = MyCPU;
    }

    M6502StackOperationTests &SetRegister(MOS6502::Byte MOS6502::CPU::*RegisterToTest, MOS6502::Byte Value)
    {
        MyCPU.*RegisterToTest = Value;
        ModelCPU.*RegisterToTest = Value;
        return *this;
    }

    M6502StackOperationTests &SetFlag(bool PresetValue)
    {
        MyCPU.Flag.Z = MyCPU.Flag.N = PresetValue;
        return *this;
    }

    M6502StackOperationTests &SetFlagZ(bool PresetValue)
    {
        MyCPU.Flag.Z = PresetValue;
        return *this;
    }

    M6502StackOperationTests &SetFlagN(bool PresetValue)
    {
        MyCPU.Flag.N = PresetValue;
        return *this;
    }

    M6502StackOperationTests &Store(MOS6502::Word Address, MOS6502::Byte Value)
    {
        bar[Address] = Value;
        return *this;
    }

    // Add Program in
    M6502StackOperationTests &LoadProgram(std::initializer_list<MOS6502::Byte> OpCodes)
    {
        for (auto code : OpCodes)
        {
            bar[PC++] = code;
        }
        return *this;
    }

    void VerifyStates(std::int32_t RequestedCycles, std::int32_t ExpectedCycles, bool ExpectedBitZ = false,
                      bool ExpectedBitN = false)
    {
        std::int32_t ActualCycles{MyCPU.Execute(RequestedCycles, bar)};
        REQUIRE(ActualCycles == ExpectedCycles);

        REQUIRE(MyCPU.X == MyCPU.SP);
        REQUIRE(MyCPU.Flag.Z == ExpectedBitZ);
        REQUIRE(MyCPU.Flag.N == ExpectedBitN);
    }

    void VerifyTXSStates(std::int32_t RequestedCycles, std::int32_t ExpectedCycles)
    {
        std::int32_t ActualCycles{MyCPU.Execute(RequestedCycles, bar)};
        REQUIRE(ActualCycles == ExpectedCycles);
        REQUIRE(MyCPU.SP == MyCPU.X);
        REQUIRE(MyCPU.CPS == ModelCPU.CPS);
    }

    void VerifyPHFamilyStatus(std::int32_t RequestedCycles, MOS6502::Byte ExpectedValue, MOS6502::Byte ExpectedSP,
                              std::int32_t ExpectedCycles)
    {
        std::int32_t ActualCycles{MyCPU.Execute(RequestedCycles, bar)};
        REQUIRE(ActualCycles == ExpectedCycles);
        REQUIRE(bar[MyCPU.SPToAddress() + 1] == ExpectedValue);
        REQUIRE(MyCPU.CPS == ModelCPU.CPS);
        REQUIRE(MyCPU.SP == ExpectedSP);
    }

    void VerifyPLAStatus(std::int32_t RequestedCycles, MOS6502::Byte ExpectedValue, MOS6502::Byte ExpectedSP,
                         std::int32_t ExpectedCycles)
    {
        std::int32_t ActualCycles{MyCPU.Execute(RequestedCycles, bar)};
        REQUIRE(ActualCycles == ExpectedCycles);
        REQUIRE(MyCPU.A == ExpectedValue);
        REQUIRE(MyCPU.SP == ExpectedSP);
    }

    void VerifyPLAZeroStatus(std::int32_t RequestedCycles, MOS6502::Byte ExpectedValue, MOS6502::Byte ExpectedSP,
                             std::int32_t ExpectedCycles)
    {
        VerifyPLAStatus(RequestedCycles, ExpectedValue, ExpectedSP, ExpectedCycles);
        REQUIRE(MyCPU.Flag.Z == true);
        REQUIRE(MyCPU.Flag.N == false);
    }

    void VerifyPLANegativeStatus(std::int32_t RequestedCycles, MOS6502::Byte ExpectedValue, MOS6502::Byte ExpectedSP,
                                 std::int32_t ExpectedCycles)
    {
        VerifyPLAStatus(RequestedCycles, ExpectedValue, ExpectedSP, ExpectedCycles);
        REQUIRE(MyCPU.Flag.N == true);
        REQUIRE(MyCPU.Flag.Z == false);
    }

    void VerifyPLPStatus(std::int32_t RequestedCycles, MOS6502::Byte ExpectedValue, MOS6502::Byte ExpectedSP,
                         std::int32_t ExpectedCycles)
    {
        std::int32_t ActualCycles{MyCPU.Execute(RequestedCycles, bar)};
        REQUIRE(ActualCycles == ExpectedCycles);
        REQUIRE(MyCPU.CPS == ExpectedValue);
        REQUIRE(MyCPU.SP == ExpectedSP);
    }

    static void TestTransferringStackPointerToTheXRegister(MOS6502::Byte OpcodeToTest)
    {
        M6502StackOperationTests{0xFF00}
            .SetFlag(true)
            .SetRegister(&CPU::X, 0x00)
            .SetRegister(&CPU::SP, 0x01)
            .LoadProgram({OpcodeToTest})
            .VerifyStates(2, 2);
    }

    static void TestTransferringAZeroStackPointerToTheXRegister(MOS6502::Byte OpcodeToTest)
    {
        M6502StackOperationTests{0xFF00}
            .SetFlag(true)
            .SetRegister(&CPU::X, 0x09)
            .SetRegister(&CPU::SP, 0x00)
            .LoadProgram({OpcodeToTest})
            .VerifyStates(2, 2, true);
    }

    static void TestTransferringNegativeStackPointerToTheXRegister(MOS6502::Byte OpcodeToTest)
    {
        M6502StackOperationTests{0xFF00}
            .SetFlag(false)
            .SetRegister(&CPU::X, 0x00)
            .SetRegister(&CPU::SP, 0b10000000)
            .LoadProgram({OpcodeToTest})
            .VerifyStates(2, 2, false, true);
    }

    static void TestTransferringTheXRegisterToStackPointer(MOS6502::Byte OpcodeToTest)
    {
        M6502StackOperationTests{0xFF00}
            .SetRegister(&CPU::X, 0xFF)
            .SetRegister(&CPU::SP, 0)
            .LoadProgram({OpcodeToTest})
            .VerifyTXSStates(2, 2);
    }

    static void TestPushingTheARegisterOntoStack(MOS6502::Byte OpcodeToTest)
    {
        M6502StackOperationTests{0xFF00}
            .SetRegister(&CPU::A, 0x56)
            .LoadProgram({OpcodeToTest})
            .VerifyPHFamilyStatus(3, 0x56, 0xFE, 3);
    }

    static void TestPushingTheProcessorStatusOntoStack(MOS6502::Byte OpcodeToTest)
    {
        M6502StackOperationTests{0xFF00}
            .SetRegister(&CPU::CPS, 0xCC)
            .LoadProgram({OpcodeToTest})
            .VerifyPHFamilyStatus(3, 0xCC, 0xFE, 3);
    }

    static void TestPullingTheARegisterFromStack(MOS6502::Byte OpcodeToTest)
    {
        M6502StackOperationTests{0xFF00}
            .SetRegister(&CPU::A, 0x00)
            .SetRegister(&CPU::SP, 0xFE)
            .Store(0x01FF, 0x11)
            .LoadProgram({OpcodeToTest})
            .VerifyPLAStatus(4, 0x11, 0xFF, 4);
    }

    static void TestPullingTheZeroValuedARegisterFromStack(MOS6502::Byte OpcodeToTest)
    {
        M6502StackOperationTests{0xFF00}
            .SetFlagZ(false)
            .SetFlagN(true)
            .SetRegister(&CPU::A, 0x24)
            .SetRegister(&CPU::SP, 0xFE)
            .Store(0x01FF, 0x00)
            .LoadProgram({OpcodeToTest})
            .VerifyPLAZeroStatus(4, 0x00, 0xFF, 4);
    }

    static void TestPullingTheNegativeValuedARegisterFromStack(MOS6502::Byte OpcodeToTest)
    {
        M6502StackOperationTests{0xFF00}
            .SetFlagZ(true)
            .SetFlagN(false)
            .SetRegister(&CPU::A, 0x24)
            .SetRegister(&CPU::SP, 0xFE)
            .Store(0x01FF, 0b10000001)
            .LoadProgram({OpcodeToTest})
            .VerifyPLANegativeStatus(4, 0b10000001, 0xFF, 4);
    }

    static void TestPullingTheProcessorStatusFromStack(MOS6502::Byte OpcodeToTest)
    {
        M6502StackOperationTests{0xFF00}
            .SetRegister(&CPU::SP, 0xFE)
            .SetRegister(&CPU::CPS, 0)
            .Store(0x01FF, 0x86)
            .LoadProgram({OpcodeToTest})
            .VerifyPLPStatus(4, 0x86, 0xFF, 4);
    }
};

TEST_CASE("Transferring Stack Pointer into The X Register", "[TSXNORM]")
{
    M6502StackOperationTests::TestTransferringStackPointerToTheXRegister(CPU::INST_TSX);
}

TEST_CASE("Transferring Zero Stack Pointer into The X Register", "[TSXZSP]")
{
    M6502StackOperationTests::TestTransferringAZeroStackPointerToTheXRegister(CPU::INST_TSX);
}

TEST_CASE("Transferring Negative Stack Pointer into The X Register", "[TSXNSP]")
{
    M6502StackOperationTests::TestTransferringNegativeStackPointerToTheXRegister(CPU::INST_TSX);
}

TEST_CASE("Transferring the X register into the stack pointer", "[TXSNORM]")
{
    M6502StackOperationTests::TestTransferringTheXRegisterToStackPointer(CPU::INST_TXS);
}

TEST_CASE("Pushing a copy of the accumulator into the stack pointer", "[PHANORM]")
{
    M6502StackOperationTests::TestPushingTheARegisterOntoStack(CPU::INST_PHA);
}

TEST_CASE("Pushing a copy of the status flags into the stack pointer", "[PHPNORM]")
{
    M6502StackOperationTests::TestPushingTheProcessorStatusOntoStack(CPU::INST_PHP);
}

TEST_CASE("Pulling a copy of the accumulator from the stack pointer", "[PLANORM]")
{
    M6502StackOperationTests::TestPullingTheARegisterFromStack(CPU::INST_PLA);
}

TEST_CASE("Pulling a zero copy of the accumulator from the stack pointer", "[PLAZERO]")
{
    M6502StackOperationTests::TestPullingTheZeroValuedARegisterFromStack(CPU::INST_PLA);
}

TEST_CASE("Pulling a negative copy of the accumulator from the stack pointer", "[PLANEG]")
{
    M6502StackOperationTests::TestPullingTheNegativeValuedARegisterFromStack(CPU::INST_PLA);
}

TEST_CASE("Pulling a copy of the complete status from the stack pointer", "[PLPNORM]")
{
    M6502StackOperationTests::TestPullingTheProcessorStatusFromStack(CPU::INST_PLP);
}