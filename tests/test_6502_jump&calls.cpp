import cpu;
#include "catch2/catch_test_macros.hpp"

using MOS6502::Byte;
using MOS6502::CPU;
using MOS6502::Memory;
using MOS6502::Word;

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

    void VerifyStates(std::int32_t RequestedCycles, Byte ExpectedValue, std::int32_t ExpectedCycles)
    {

        std::int32_t ActualCycles{MyCPU.Execute(RequestedCycles, bar)};
        REQUIRE(ActualCycles == ExpectedCycles);

        REQUIRE(MyCPU.A == ExpectedValue);
        REQUIRE(MyCPU.C == ModelCPU.C);
        REQUIRE(MyCPU.B == ModelCPU.B);
        REQUIRE(MyCPU.D == ModelCPU.D);
        REQUIRE(MyCPU.I == ModelCPU.I);
        REQUIRE(MyCPU.V == ModelCPU.V);
        REQUIRE(MyCPU.Z == ModelCPU.Z);
        REQUIRE(MyCPU.N == ModelCPU.N);
    }

    // Write a little program inline, that can jump to a place in memory, jump back, and execute 1 instruction

    static void TestJumpingToASubroutineAndBack(MOS6502::Byte OpcodeToTest)
    {
        M6502JumpAndCallTests{0xFF00}
            .LoadProgram({OpcodeToTest, 0x33, 0x22, CPU::INST_LDA_IMM, 0x49})
            .Store(0x2233, CPU::INST_RTS)
            .VerifyStates(6 + 6 + 2, 0x49, 6 + 6 + 2);
    }
};

TEST_CASE("CPU Jump to Subroutine and Jump Back Test", "[JMPSR]")
{
    M6502JumpAndCallTests::TestJumpingToASubroutineAndBack(CPU::INST_JSR);
}