import cpu;
#include "catch2/catch_test_macros.hpp"

using MOS6502::Byte;
using MOS6502::CPU;
using MOS6502::Memory;
using MOS6502::Word;

class M6502IncrementDecrementTests
{
    Memory bar;
    CPU MyCPU;
    CPU ModelCPU;
    Word PC{0xFFFC};

public:
    M6502IncrementDecrementTests(Word customizedPC = 0xFFFC) : PC(customizedPC)
    {
        MyCPU.Reset(bar);
        MyCPU.PC = customizedPC;
        ModelCPU = MyCPU;
    }

    M6502IncrementDecrementTests &SetRegister(MOS6502::Byte MOS6502::CPU::*RegisterToTest, MOS6502::Byte Value)
    {
        MyCPU.*RegisterToTest = Value;
        ModelCPU.*RegisterToTest = Value;
        return *this;
    }

    M6502IncrementDecrementTests &Store(MOS6502::Word Address, MOS6502::Byte Value)
    {
        bar[Address] = Value;
        return *this;
    }

    M6502IncrementDecrementTests &LoadProgram(std::initializer_list<MOS6502::Byte> OpCodes)
    {
        for (auto code : OpCodes)
        {
            bar[PC++] = code;
        }
        return *this;
    }

    M6502IncrementDecrementTests &SetFlag(MOS6502::Byte Mask, bool WillSet)
    {
        if (WillSet)
        {
            MyCPU.CPS |= Mask;
            ModelCPU.CPS |= Mask;
        }
        else
        {
            MyCPU.CPS &= (~Mask);
            ModelCPU.CPS &= (~Mask);
        }
        return *this;
    }

    void VerifyStates(std::int32_t RequestedCycles, MOS6502::Byte MOS6502::CPU::*DesinationRegister,
                      MOS6502::Byte ExpectedValue, std::int32_t ExpectedCycles)
    {
        ModelCPU.*DesinationRegister = ExpectedValue;
        std::int32_t ActualCycles{MyCPU.Execute(RequestedCycles, bar)};
        REQUIRE(ActualCycles == ExpectedCycles);

        REQUIRE(MyCPU.A == ModelCPU.A);
        REQUIRE(MyCPU.X == ModelCPU.X);
        REQUIRE(MyCPU.Y == ModelCPU.Y);

        REQUIRE(MyCPU.Flag.Z == (ExpectedValue == 0));
        REQUIRE(MyCPU.Flag.N == ((ExpectedValue & 0b1000'0000) >> 7));
        REQUIRE(MyCPU.Flag.C == ModelCPU.Flag.C);
        REQUIRE(MyCPU.Flag.I == ModelCPU.Flag.I);
        REQUIRE(MyCPU.Flag.D == ModelCPU.Flag.D);
        REQUIRE(MyCPU.Flag.B == ModelCPU.Flag.B);
        REQUIRE(MyCPU.Flag.V == ModelCPU.Flag.V);
        REQUIRE(MyCPU.Flag.U == ModelCPU.Flag.U);
    }

    void VerifyStates(std::int32_t RequestedCycles, MOS6502::Word TargetAddress, MOS6502::Byte ValueAfterOperation,
                      std::int32_t ExpectedCycles)
    {

        std::int32_t ActualCycles{MyCPU.Execute(RequestedCycles, bar)};
        REQUIRE(ActualCycles == ExpectedCycles);

        REQUIRE(bar[TargetAddress] == ValueAfterOperation);

        REQUIRE(MyCPU.A == ModelCPU.A);
        REQUIRE(MyCPU.X == ModelCPU.X);
        REQUIRE(MyCPU.Y == ModelCPU.Y);

        REQUIRE(MyCPU.Flag.Z == (ValueAfterOperation == 0));
        REQUIRE(MyCPU.Flag.N == ((ValueAfterOperation & 0b1000'0000) >> 7));
        REQUIRE(MyCPU.Flag.C == ModelCPU.Flag.C);
        REQUIRE(MyCPU.Flag.I == ModelCPU.Flag.I);
        REQUIRE(MyCPU.Flag.D == ModelCPU.Flag.D);
        REQUIRE(MyCPU.Flag.B == ModelCPU.Flag.B);
        REQUIRE(MyCPU.Flag.V == ModelCPU.Flag.V);
        REQUIRE(MyCPU.Flag.U == ModelCPU.Flag.U);
    }

    template <auto RegisterWorkingOn>
    static void TestOperationsOnRegister(MOS6502::Byte OpcodeToTest, MOS6502::Byte ValueAtFirst,
                                         MOS6502::Byte ValueAfterOperation)
    {

        M6502IncrementDecrementTests{0xFF00}
            .SetRegister(RegisterWorkingOn, ValueAtFirst)
            .SetFlag(0b1000'0000, (ValueAtFirst & 0b1000'0000) >> 7)
            .SetFlag(0b0000'0010, ValueAtFirst == 0)
            .LoadProgram({OpcodeToTest})
            .VerifyStates(2, RegisterWorkingOn, ValueAfterOperation, 2);
    }

    static void TestOperationsOnMemoryAddress(std::initializer_list<MOS6502::Byte> Program, MOS6502::Byte ValueAtFirst,
                                              MOS6502::Byte ValueAfterOperation, MOS6502::Word TargetAddress,
                                              std::int32_t RequestedCycles, std::int32_t ExpectedCycles,
                                              const std::optional<MOS6502::Byte> &RegXValue = std::nullopt)
    {
        M6502IncrementDecrementTests MainTest{0xFF00};
        if (RegXValue)
        {
            MainTest.SetRegister(&CPU::X, RegXValue.value());
        }
        MainTest.SetFlag(0b1000'0000, (ValueAtFirst & 0b1000'0000) >> 7)
            .SetFlag(0b0000'0010, ValueAtFirst == 0)
            .LoadProgram(Program)
            .Store(TargetAddress, ValueAtFirst)
            .VerifyStates(RequestedCycles, TargetAddress, ValueAfterOperation, ExpectedCycles);
    }

    static void TestExecutingActualProgram002()
    {
        M6502IncrementDecrementTests test;

        /*
            * = $1000

            lda #00 ; Load the accumulator with 00
            sta $42 ; Store the A register at some zero page address

            start
            inc $42
            ldx $42
            inx
            jmp start ; Go back and store again
        */
        std::vector<Byte> Prog{0x00, 0x10, 0xA9, 0x00, 0x85, 0x42, 0xE6, 0x42, 0xA6, 0x42, 0xE8, 0x4C, 0x04, 0x10};
        // After I have loaded the program in, the program counter needs to be set to the place that I want to start the
        // execution
        Word StartAddress{test.MyCPU.LoadProgram(Prog, test.bar)};
        test.MyCPU.PC = StartAddress;

        for (std::int32_t Clock{1000}; Clock > 0;)
        {
            Clock -= test.MyCPU.Execute(1, test.bar);
            test.MyCPU.PrintStatus();
        }
    }
};

TEST_CASE("INX for Zero Value", "[INXZV]")
{
    M6502IncrementDecrementTests::TestOperationsOnRegister<&CPU::X>(CPU::INST_INX, 0x0, 0x1);
}

TEST_CASE("INX for 255", "[INX255]")
{
    // Note: Will this instruction wrap?
    M6502IncrementDecrementTests::TestOperationsOnRegister<&CPU::X>(CPU::INST_INX, 0xFF, 0x0);
}

TEST_CASE("INX for Negative Value", "[INXNV]")
{
    M6502IncrementDecrementTests::TestOperationsOnRegister<&CPU::X>(CPU::INST_INX, 0b10001000, 0b10001001);
}

TEST_CASE("INY for Zero Value", "[INYZV]")
{
    M6502IncrementDecrementTests::TestOperationsOnRegister<&CPU::Y>(CPU::INST_INY, 0x0, 0x1);
}

TEST_CASE("INY for 255", "[INY255]")
{
    // Note: Will this instruction wrap?
    M6502IncrementDecrementTests::TestOperationsOnRegister<&CPU::Y>(CPU::INST_INY, 0xFF, 0x0);
}

TEST_CASE("INY for Negative Value", "[INYNV]")
{
    M6502IncrementDecrementTests::TestOperationsOnRegister<&CPU::Y>(CPU::INST_INY, 0b10001000, 0b10001001);
}

TEST_CASE("DEY for Zero Value", "[DEYZV]")
{
    M6502IncrementDecrementTests::TestOperationsOnRegister<&CPU::Y>(CPU::INST_DEY, 0x0, 0xFF); // Wrap?
}

TEST_CASE("DEY for 255", "[DEY255]")
{
    // Note: Will this instruction wrap?
    M6502IncrementDecrementTests::TestOperationsOnRegister<&CPU::Y>(CPU::INST_DEY, 0xFF, 0xFE);
}

TEST_CASE("DEY for Negative Value", "[DEYNV]")
{
    M6502IncrementDecrementTests::TestOperationsOnRegister<&CPU::Y>(CPU::INST_DEY, 0b10001001, 0b10001000);
}

TEST_CASE("DEX for Zero Value", "[DEXZV]")
{
    M6502IncrementDecrementTests::TestOperationsOnRegister<&CPU::X>(CPU::INST_DEX, 0x0, 0xFF); // Wrap?
}

TEST_CASE("DEX for 255", "[DEX255]")
{
    // Note: Will this instruction wrap?
    M6502IncrementDecrementTests::TestOperationsOnRegister<&CPU::X>(CPU::INST_DEX, 0xFF, 0xFE);
}

TEST_CASE("DEX for Negative Value", "[DEXNV]")
{
    M6502IncrementDecrementTests::TestOperationsOnRegister<&CPU::X>(CPU::INST_DEX, 0b10001001, 0b10001000);
}

TEST_CASE("DEC Zero Page Mode", "[DECZRP]")
{
    M6502IncrementDecrementTests::TestOperationsOnMemoryAddress({CPU::INST_DEC_ZRP, 0x42}, 0x57, 0x56, 0x42, 5, 5);
}

TEST_CASE("DEC Zero Page X Mode", "[DECZRPX]")
{
    M6502IncrementDecrementTests::TestOperationsOnMemoryAddress({CPU::INST_DEC_ZRPX, 0x42}, 0x57, 0x56, 0x42 + 0x10, 6,
                                                                6, 0x10);
}

TEST_CASE("DEC Absolute Mode", "[DECABS]")
{
    M6502IncrementDecrementTests::TestOperationsOnMemoryAddress({CPU::INST_DEC_ABS, 0x33, 0x22}, 0x57, 0x56, 0x2233, 6,
                                                                6);
}

TEST_CASE("DEC Absolute X Mode", "[DECABSX]")
{
    M6502IncrementDecrementTests::TestOperationsOnMemoryAddress({CPU::INST_DEC_ABSX, 0x33, 0x22}, 0x57, 0x56,
                                                                0x2233 + 0x10, 7, 7, 0x10);
}

TEST_CASE("INC Zero Page Mode", "[INCZRP]")
{
    M6502IncrementDecrementTests::TestOperationsOnMemoryAddress({CPU::INST_INC_ZRP, 0x42}, 0x57, 0x58, 0x42, 5, 5);
}

TEST_CASE("INC Zero Page X Mode", "[INCZRPX]")
{
    M6502IncrementDecrementTests::TestOperationsOnMemoryAddress({CPU::INST_INC_ZRPX, 0x42}, 0x57, 0x58, 0x42 + 0x10, 6,
                                                                6, 0x10);
}

TEST_CASE("INC Absolute Mode", "[INCABS]")
{
    M6502IncrementDecrementTests::TestOperationsOnMemoryAddress({CPU::INST_INC_ABS, 0x33, 0x22}, 0x57, 0x58, 0x2233, 6,
                                                                6);
}

TEST_CASE("INC Absolute X Mode", "[INCABSX]")
{
    M6502IncrementDecrementTests::TestOperationsOnMemoryAddress({CPU::INST_INC_ABSX, 0x33, 0x22}, 0x57, 0x58,
                                                                0x2233 + 0x10, 7, 7, 0x10);
}

TEST_CASE("Run actual program 2", "[RAP2]")
{
    M6502IncrementDecrementTests::TestExecutingActualProgram002();
}
