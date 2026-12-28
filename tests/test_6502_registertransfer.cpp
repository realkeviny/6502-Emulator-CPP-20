import cpu;
#include "catch2/catch_test_macros.hpp"

using MOS6502::Byte;
using MOS6502::CPU;
using MOS6502::Memory;
using MOS6502::Word;

class M6502RegisterTransferTests
{
    Memory bar;
    CPU MyCPU;
    CPU ModelCPU;
    Word PC{0xFFFC};

public:
    M6502RegisterTransferTests(Word customizedPC = 0xFFFC) : PC(customizedPC)
    {
        MyCPU.Reset(bar);
        MyCPU.PC = customizedPC;
        ModelCPU = MyCPU;
    }

    M6502RegisterTransferTests &SetRegister(MOS6502::Byte MOS6502::CPU::*RegisterToTest, MOS6502::Byte Value)
    {
        MyCPU.*RegisterToTest = Value;
        ModelCPU.*RegisterToTest = Value;
        return *this;
    }

    M6502RegisterTransferTests &Store(MOS6502::Word Address, MOS6502::Byte Value)
    {
        bar[Address] = Value;
        return *this;
    }

    M6502RegisterTransferTests &LoadProgram(std::initializer_list<MOS6502::Byte> OpCodes)
    {
        for (auto code : OpCodes)
        {
            bar[PC++] = code;
        }
        return *this;
    }

    M6502RegisterTransferTests &SetFlag(MOS6502::Byte Mask, bool WillSet)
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
                      MOS6502::Byte TransferredValue, std::int32_t ExpectedCycles)
    {
        ModelCPU.*DesinationRegister = TransferredValue;
        std::int32_t ActualCycles{MyCPU.Execute(RequestedCycles, bar)};
        REQUIRE(ActualCycles == ExpectedCycles);

        REQUIRE(MyCPU.A == ModelCPU.A);
        REQUIRE(MyCPU.X == ModelCPU.X);
        REQUIRE(MyCPU.Y == ModelCPU.Y);

        REQUIRE(MyCPU.Flag.Z == (TransferredValue == 0));
        REQUIRE(MyCPU.Flag.N == ((TransferredValue & 0b1000'0000) >> 7));
        REQUIRE(MyCPU.Flag.C == ModelCPU.Flag.C);
        REQUIRE(MyCPU.Flag.I == ModelCPU.Flag.I);
        REQUIRE(MyCPU.Flag.D == ModelCPU.Flag.D);
        REQUIRE(MyCPU.Flag.B == ModelCPU.Flag.B);
        REQUIRE(MyCPU.Flag.V == ModelCPU.Flag.V);
        REQUIRE(MyCPU.Flag.U == ModelCPU.Flag.U);
    }

    template <auto SourceRegister, auto DestinationRegister>
    static void TestRegisterTranferring(MOS6502::Byte OpcodeToTest, MOS6502::Byte SrcValue, MOS6502::Byte DstValue)
    {
        M6502RegisterTransferTests{0xFF00}
            .SetRegister(SourceRegister, SrcValue)
            .SetRegister(DestinationRegister, DstValue)
            .SetFlag(0b1000'0000, DstValue & 0b1000'0000)
            .SetFlag(0b0000'0010, DstValue == 0)
            .LoadProgram({OpcodeToTest})
            .VerifyStates(2, DestinationRegister, SrcValue, 2);
    }
};

TEST_CASE("TAX Non-Negative & Zero Value Test", "[TAXNORM]")
{
    M6502RegisterTransferTests::TestRegisterTranferring<&CPU::A, &CPU::X>(CPU::INST_TAX, 0x67, 0x33);
}

TEST_CASE("TAX Zero Value Test", "[TAXZERO]")
{
    M6502RegisterTransferTests::TestRegisterTranferring<&CPU::A, &CPU::X>(CPU::INST_TAX, 0x0, 0x80);
}

TEST_CASE("TAX Negative Value Test", "[TAXNEGATE]")
{
    M6502RegisterTransferTests::TestRegisterTranferring<&CPU::A, &CPU::X>(CPU::INST_TAX, 0b1000'1011, 0x0);
}

TEST_CASE("TAY Non-Negative & Zero Value Test", "[TAYNORM]")
{
    M6502RegisterTransferTests::TestRegisterTranferring<&CPU::A, &CPU::Y>(CPU::INST_TAY, 0x67, 0x33);
}

TEST_CASE("TAY Zero Value Test", "[TAYZERO]")
{
    M6502RegisterTransferTests::TestRegisterTranferring<&CPU::A, &CPU::Y>(CPU::INST_TAY, 0x0, 0x80);
}

TEST_CASE("TAY Negative Value Test", "[TAYNEGATE]")
{
    M6502RegisterTransferTests::TestRegisterTranferring<&CPU::A, &CPU::Y>(CPU::INST_TAY, 0b1000'1011, 0x0);
}

TEST_CASE("TXA Non-Negative & Zero Value Test", "[TXANORM]")
{
    M6502RegisterTransferTests::TestRegisterTranferring<&CPU::X, &CPU::A>(CPU::INST_TXA, 0x67, 0x33);
}

TEST_CASE("TXA Zero Value Test", "[TXAZERO]")
{
    M6502RegisterTransferTests::TestRegisterTranferring<&CPU::X, &CPU::A>(CPU::INST_TXA, 0x0, 0x80);
}

TEST_CASE("TXA Negative Value Test", "[TXANEGATE]")
{
    M6502RegisterTransferTests::TestRegisterTranferring<&CPU::X, &CPU::A>(CPU::INST_TXA, 0b1000'1011, 0x0);
}

TEST_CASE("TYA Non-Negative & Zero Value Test", "[TYANORM]")
{
    M6502RegisterTransferTests::TestRegisterTranferring<&CPU::Y, &CPU::A>(CPU::INST_TYA, 0x67, 0x33);
}

TEST_CASE("TYA Zero Value Test", "[TYAZERO]")
{
    M6502RegisterTransferTests::TestRegisterTranferring<&CPU::Y, &CPU::A>(CPU::INST_TYA, 0x0, 0x80);
}

TEST_CASE("TYA Negative Value Test", "[TYANEGATE]")
{
    M6502RegisterTransferTests::TestRegisterTranferring<&CPU::Y, &CPU::A>(CPU::INST_TYA, 0b1000'1011, 0x0);
}