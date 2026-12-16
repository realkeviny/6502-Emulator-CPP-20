import cpu;
#include "catch2/catch_test_macros.hpp"

using MOS6502::Byte;
using MOS6502::CPU;
using MOS6502::Memory;
using MOS6502::Word;

/**
 * @class M6502JumpAndCallTests
 * @brief Fluent test harness and static test suite for MOS 6502 control-flow, stack, and jump instructions.
 *
 * @par Pattern 1: Parameterized Static Helper (Standard Jump & Subroutine Scenarios)
 * @code
 * TEST_CASE("<INSTRUCTION_NAME> <SCENARIO_DESCRIPTION>", "[<TAG>]")
 * {
 *     // Invokes pre-packaged control-flow test suites (JSR, RTS, JMP);
 *     // automatically validates cycles, target PC, stack pointer behavior, and untouched CPS flags.
 *     M6502JumpAndCallTests::<TEST_HELPER_METHOD>(CPU::<OPCODE>);
 * }
 * @endcode
 *
 * @par Pattern 2: Fluent Chaining Pattern (Custom Control-Flow & Jump-Table Scenarios)
 * @code
 * TEST_CASE("<INSTRUCTION_NAME> <SCENARIO_DESCRIPTION>", "[<TAG>]")
 * {
 *     M6502JumpAndCallTests{[<CUSTOM_START_PC>]} // Defaults to 0xFFFC if omitted
 *         // 1. [Pre-Conditions] Configure initial CPU registers (optional)
 *         //    Accepts register member pointers, e.g., &CPU::A, &CPU::X, &CPU::Y
 *         [.SetRegister(&CPU::<REGISTER>, <INITIAL_VALUE>)]...
 *
 *         // 2. [Memory & Subroutines] Pre-populate target subroutines, indirect vectors, or data (optional)
 *         //    e.g., placing CPU::INST_RTS at a subroutine entry or storing a 16-bit target pointer
 *         [.Store(<TARGET_ADDRESS>, <BYTE_VALUE>)]...
 *
 *         // 3. [Code Stream] Stream executable machine code starting at PC
 *         //    Accepts arbitrary byte sequences: Opcode + Operands (0-2 bytes)
 *         //    or multi-instruction call-and-return blocks.
 *         .LoadProgram({<OPCODE> [, <OPERAND_BYTES>...]})
 *
 *         // 4. [Execution & Invariants] Step cycles, assert control flow, and verify untouched state
 *         //    Option A: Control-flow & idle state verification (validates cycles, untouched CPS flags,
 *         //              stack pointer invariance or expected SP shift via template flag, and optional target PC)
 *         .VerifyIdleStates<[<EXPECTED_SP_CHANGES>]>(<REQUESTED_CYCLES>, [<EXPECTED_PC>,] <EXPECTED_CYCLES>);
 *
 *         //    Option B: Post-return execution verification (validates cycles, untouched CPS & SP,
 *         //              and accumulator A against baseline or an expected post-return value)
 *         //    .VerifyStates(<REQUESTED_CYCLES>, [<EXPECTED_A>,] <EXPECTED_CYCLES>);
 * }
 * @endcode
 */

class M6502JumpAndCallTests
{
    Memory bar;
    CPU MyCPU;
    CPU ModelCPU;
    Word PC{0xFFFC};

public:
    M6502JumpAndCallTests(Word customizedPC = 0xFFFC) : PC(customizedPC)
    {
        MyCPU.Reset(bar);
        MyCPU.PC = customizedPC;
        ModelCPU = MyCPU;
    }

    M6502JumpAndCallTests &SetRegister(MOS6502::Byte MOS6502::CPU::*RegisterToTest, MOS6502::Byte Value)
    {
        MyCPU.*RegisterToTest = Value;
        return *this;
    }

    M6502JumpAndCallTests &Store(MOS6502::Word Address, MOS6502::Byte Value)
    {
        bar[Address] = Value;
        return *this;
    }

    // Add Program in
    M6502JumpAndCallTests &LoadProgram(std::initializer_list<MOS6502::Byte> OpCodes)
    {
        for (auto code : OpCodes)
        {
            bar[PC++] = code;
        }
        return *this;
    }

    void VerifyStates(std::int32_t RequestedCycles, std::int32_t ExpectedCycles)
    {
        std::int32_t ActualCycles{MyCPU.Execute(RequestedCycles, bar)};
        REQUIRE(ActualCycles == ExpectedCycles);

        REQUIRE(MyCPU.A == ModelCPU.A);
        REQUIRE(MyCPU.CPS == ModelCPU.CPS);
        REQUIRE(MyCPU.SP == ModelCPU.SP);
    }

    void VerifyStates(std::int32_t RequestedCycles, Byte ExpectedValue, std::int32_t ExpectedCycles)
    {
        ModelCPU.A = ExpectedValue;
        VerifyStates(RequestedCycles, ExpectedCycles);
    }

    template <bool ExpectedSPChanges = false>
    void VerifyIdleStates(std::int32_t RequestedCycles, std::int32_t ExpectedCycles)
    {
        std::int32_t ActualCycles{MyCPU.Execute(RequestedCycles, bar)};
        REQUIRE(ActualCycles == ExpectedCycles);
        REQUIRE(MyCPU.CPS == ModelCPU.CPS);
        if constexpr (ExpectedSPChanges)
            REQUIRE(MyCPU.SP != ModelCPU.SP);
        else
            REQUIRE(MyCPU.SP == ModelCPU.SP);
    }

    template <bool ExpectedSPChanges = false>
    void VerifyIdleStates(std::int32_t RequestedCycles, Word ExpectedPCPosition, std::int32_t ExpectedCycles)
    {
        VerifyIdleStates<ExpectedSPChanges>(RequestedCycles, ExpectedCycles);
        REQUIRE(MyCPU.PC == ExpectedPCPosition);
    }

    // Write a little program inline, that can jump to a place in memory, jump back, and execute 1 instruction

    static void TestJumpingToASubroutineAndBack(MOS6502::Byte OpcodeToTest)
    {
        M6502JumpAndCallTests{0xFF00}
            .LoadProgram({OpcodeToTest, 0x33, 0x22, CPU::INST_LDA_IMM, 0x49})
            .Store(0x2233, CPU::INST_RTS)
            .VerifyStates(6 + 6 + 2, 0x49, 6 + 6 + 2);
    }

    static void TestIfStatusFlagsRemainUnchangedforJSR(MOS6502::Byte OpcodeToTest)
    {
        M6502JumpAndCallTests{0xFF00}.LoadProgram({OpcodeToTest, 0x33, 0x22}).VerifyIdleStates<true>(6, 0x2233, 6);
    }

    static void TestIfStatusFlagsRemainUnchangedforRTS(MOS6502::Byte OpcodeToTest)
    {
        M6502JumpAndCallTests{0xFF00}
            .LoadProgram({OpcodeToTest, 0x33, 0x22})
            .Store(0x2233, CPU::INST_RTS)
            .VerifyIdleStates(6 + 6, 0xFF03, 6 + 6);
    }

    static void TestJumpingToANewLocationInTheProgramAbsoluteMode(MOS6502::Byte OpcodeToTest)
    {
        M6502JumpAndCallTests{0xFF00}.LoadProgram({OpcodeToTest, 0x33, 0x22}).VerifyIdleStates(3, 0x2233, 3);
    }

    static void TestJumpingToANewLocationInTheProgramIndirectMode(MOS6502::Byte OpcodeToTest)
    {
        M6502JumpAndCallTests{0xFF00}
            .LoadProgram({OpcodeToTest, 0x33, 0x22})
            .Store(0x2233, 0x00)
            .Store(0x2234, 0x65)
            .VerifyIdleStates(5, 0x6500, 5);
    }
};

TEST_CASE("CPU Jump to Subroutine and Jump Back Test", "[JSRTS]")
{
    M6502JumpAndCallTests::TestJumpingToASubroutineAndBack(CPU::INST_JSR);
}

TEST_CASE("CPU Jump to Subroutine won't modify processor status", "[JSRIDLE]")
{
    M6502JumpAndCallTests::TestIfStatusFlagsRemainUnchangedforJSR(CPU::INST_JSR);
}

TEST_CASE("CPU Return from Subroutine won't modify processor status", "[RTSIDLE]")
{
    M6502JumpAndCallTests::TestIfStatusFlagsRemainUnchangedforRTS(CPU::INST_JSR);
}

TEST_CASE("CPU Can Jump in absolute mode to a New Location In The Program", "[JMPABS]")
{
    M6502JumpAndCallTests::TestJumpingToANewLocationInTheProgramAbsoluteMode(CPU::INST_JMP_ABS);
}

TEST_CASE("CPU Can Jump in indirect mode to a New Location In The Program", "[JMPIND]")
{
    M6502JumpAndCallTests::TestJumpingToANewLocationInTheProgramIndirectMode(CPU::INST_JMP_IND);
}