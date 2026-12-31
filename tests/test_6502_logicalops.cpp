import cpu;
#include "catch2/catch_test_macros.hpp"

using MOS6502::Byte;
using MOS6502::CPU;
using MOS6502::Memory;
using MOS6502::Word;

enum class ECLogicalOperations
{
    AND,
    EOR,
    OR
};

/*
    * = $1000

    lda #$FF ; Load the accumulator with FF

    start
    sta $90  ; Store the accumulator at 90 in the zero page
    sta $8000 ; Store the accumulator at 8000 in memory
    eor #$CC ; Exclusive OR the A register with CC
    jmp start ; Go back and store again
*/
static std::vector<Byte> Prog{0x00, 0x10, 0xA9, 0xFF, 0x85, 0x90, 0x8D, 0x00, 0x80, 0x49, 0xCC, 0x4C, 0x02, 0x10};
class M6502LogicalOperationTests
{
    Memory bar;
    CPU MyCPU;
    CPU ModelCPU;
    Word PC{0xFFFC};

public:
    M6502LogicalOperationTests()
    {
        MyCPU.Reset(bar);
        ModelCPU = MyCPU;
    }

    M6502LogicalOperationTests &SetRegister(MOS6502::Byte MOS6502::CPU::*RegisterToTest, MOS6502::Byte Value)
    {
        MyCPU.*RegisterToTest = Value;
        ModelCPU.*RegisterToTest = Value;
        return *this;
    }

    M6502LogicalOperationTests &Write(MOS6502::Word Address, MOS6502::Byte Value)
    {
        bar[Address] = Value;
        return *this;
    }

    // Add Program in
    M6502LogicalOperationTests &LoadProgram(std::initializer_list<MOS6502::Byte> OpCodes)
    {
        for (auto code : OpCodes)
        {
            bar[PC++] = code;
        }
        return *this;
    }

    void VerifyLogicalOpsOnRegister(std::int32_t RequestedCycles, MOS6502::Byte ExpectedValue,
                                    std::int32_t ExpectedCycles)
    {
        MyCPU.Flag.Z = (ExpectedValue == 0) ? 0 : 1;
        MyCPU.Flag.N = ((ExpectedValue & 0b10000000) >> 7) ? 0 : 1;

        std::int32_t ActualCycles{MyCPU.Execute(RequestedCycles, bar)};
        REQUIRE(ActualCycles == ExpectedCycles);

        REQUIRE(MyCPU.A == ExpectedValue);
        REQUIRE(MyCPU.X == ModelCPU.X);
        REQUIRE(MyCPU.Y == ModelCPU.Y);
        REQUIRE(MyCPU.Flag.Z == (ExpectedValue == 0));
        REQUIRE(MyCPU.Flag.N == ((ExpectedValue & 0b10000000) >> 7)); // 0b10000000 is the "negative flag"

        REQUIRE(MyCPU.Flag.C == ModelCPU.Flag.C);
        REQUIRE(MyCPU.Flag.B == ModelCPU.Flag.B);
        REQUIRE(MyCPU.Flag.D == ModelCPU.Flag.D);
        REQUIRE(MyCPU.Flag.I == ModelCPU.Flag.I);
        REQUIRE(MyCPU.Flag.V == ModelCPU.Flag.V);
    }

    void VerifyBitTest(std::int32_t RequestedCycles, MOS6502::Byte MemoryValue, std::int32_t ExpectedCycles)
    {
        MyCPU.Flag.Z = ((ModelCPU.A & MemoryValue) == 0) ? 0 : 1;
        MyCPU.Flag.N = ((MemoryValue & 0b10000000) >> 7) ? 0 : 1;
        MyCPU.Flag.V = ((MemoryValue & 0b01000000) >> 6) ? 0 : 1;

        std::int32_t ActualCycles{MyCPU.Execute(RequestedCycles, bar)};
        REQUIRE(ActualCycles == ExpectedCycles);

        REQUIRE(MyCPU.A == ModelCPU.A);
        REQUIRE(MyCPU.X == ModelCPU.X);
        REQUIRE(MyCPU.Y == ModelCPU.Y);
        REQUIRE(MyCPU.Flag.Z == ((ModelCPU.A & MemoryValue) == 0));
        REQUIRE(MyCPU.Flag.N == ((MemoryValue & 0b10000000) >> 7)); // 0b10000000 is the "negative flag"
        REQUIRE(MyCPU.Flag.V == ((MemoryValue & 0b01000000) >> 6)); // 0b01000000 is the "overflow flag"

        REQUIRE(MyCPU.Flag.C == ModelCPU.Flag.C);
        REQUIRE(MyCPU.Flag.B == ModelCPU.Flag.B);
        REQUIRE(MyCPU.Flag.D == ModelCPU.Flag.D);
        REQUIRE(MyCPU.Flag.I == ModelCPU.Flag.I);
    }

    static constexpr Byte LogicalOpsExecution(MOS6502::Byte Given, MOS6502::Byte Calculate, ECLogicalOperations ECLOps)
    {
        switch (ECLOps)
        {
        case ECLogicalOperations::AND: {
            return Given & Calculate;
        }
        break;
        case ECLogicalOperations::EOR: {
            return Given ^ Calculate;
        }
        break;
        case ECLogicalOperations::OR: {
            return Given | Calculate;
        }
        break;
        }

        throw std::invalid_argument("No supported operations!");
    }

    static void TestLogicalOpsOnRegisterImmediate(ECLogicalOperations ECLOps)
    {
        switch (ECLOps)
        {
        case ECLogicalOperations::AND: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .LoadProgram({CPU::INST_AND_IMM, 0x84})
                .VerifyLogicalOpsOnRegister(2, LogicalOpsExecution(0xCC, 0x84, ECLogicalOperations::AND), 2);
        }
        break;
        case ECLogicalOperations::EOR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .LoadProgram({CPU::INST_EOR_IMM, 0x84})
                .VerifyLogicalOpsOnRegister(2, LogicalOpsExecution(0xCC, 0x84, ECLogicalOperations::EOR), 2);
        }
        break;
        case ECLogicalOperations::OR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .LoadProgram({CPU::INST_ORA_IMM, 0x84})
                .VerifyLogicalOpsOnRegister(2, LogicalOpsExecution(0xCC, 0x84, ECLogicalOperations::OR), 2);
        }
        break;
        }
    }

    static void TestLogicalOpsOnRegisterZeroPage(ECLogicalOperations ECLOps)
    {
        switch (ECLOps)
        {
        case ECLogicalOperations::AND: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .LoadProgram({CPU::INST_AND_ZRP, 0x84})
                .Write(0x84, 0x11)
                .VerifyLogicalOpsOnRegister(3, LogicalOpsExecution(0xCC, 0x11, ECLogicalOperations::AND), 3);
        }
        break;
        case ECLogicalOperations::EOR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .LoadProgram({CPU::INST_EOR_ZRP, 0x84})
                .Write(0x84, 0x11)
                .VerifyLogicalOpsOnRegister(3, LogicalOpsExecution(0xCC, 0x11, ECLogicalOperations::EOR), 3);
        }
        break;
        case ECLogicalOperations::OR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .LoadProgram({CPU::INST_ORA_ZRP, 0x84})
                .Write(0x84, 0x11)
                .VerifyLogicalOpsOnRegister(3, LogicalOpsExecution(0xCC, 0x11, ECLogicalOperations::OR), 3);
        }
        break;
        }
    }

    static void TestLogicalOpsOnRegisterZeroPageIndexed(ECLogicalOperations ECLOps, bool WrappingAround = false)
    {
        const Byte IndexValue(WrappingAround ? 0xFF : 0x05);
        const Byte ZeroPageAddr(WrappingAround ? 0x80 : 0x33);
        const Word TargetAddr(WrappingAround ? 0x007F : 0x0038);
        switch (ECLOps)
        {
        case ECLogicalOperations::AND: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::X, IndexValue)
                .LoadProgram({CPU::INST_AND_ZRPX, ZeroPageAddr})
                .Write(TargetAddr, 0x17)
                .VerifyLogicalOpsOnRegister(4, LogicalOpsExecution(0xCC, 0x17, ECLogicalOperations::AND), 4);
        }
        break;
        case ECLogicalOperations::EOR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::X, IndexValue)
                .LoadProgram({CPU::INST_EOR_ZRPX, ZeroPageAddr})
                .Write(TargetAddr, 0x17)
                .VerifyLogicalOpsOnRegister(4, LogicalOpsExecution(0xCC, 0x17, ECLogicalOperations::EOR), 4);
        }
        break;
        case ECLogicalOperations::OR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::X, IndexValue)
                .LoadProgram({CPU::INST_ORA_ZRPX, ZeroPageAddr})
                .Write(TargetAddr, 0x17)
                .VerifyLogicalOpsOnRegister(4, LogicalOpsExecution(0xCC, 0x17, ECLogicalOperations::OR), 4);
        }
        break;
        }
    }

    static void TestLogicalOpsOnRegisterAbsolute(ECLogicalOperations ECLOps)
    {
        switch (ECLOps)
        {
        case ECLogicalOperations::AND: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .LoadProgram({CPU::INST_AND_ABS, 0x80, 0x44})
                .Write(0x4480, 0x17)
                .VerifyLogicalOpsOnRegister(4, LogicalOpsExecution(0xCC, 0x17, ECLogicalOperations::AND), 4);
        }
        break;
        case ECLogicalOperations::EOR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .LoadProgram({CPU::INST_EOR_ABS, 0x80, 0x44})
                .Write(0x4480, 0x17)
                .VerifyLogicalOpsOnRegister(4, LogicalOpsExecution(0xCC, 0x17, ECLogicalOperations::EOR), 4);
        }
        break;
        case ECLogicalOperations::OR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .LoadProgram({CPU::INST_ORA_ABS, 0x80, 0x44})
                .Write(0x4480, 0x17)
                .VerifyLogicalOpsOnRegister(4, LogicalOpsExecution(0xCC, 0x17, ECLogicalOperations::OR), 4);
        }
        break;
        }
    }

    static void TestLogicalOpsOnRegisterAbsoluteX(ECLogicalOperations ECLOps)
    {
        switch (ECLOps)
        {
        case ECLogicalOperations::AND: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::X, 1)
                .LoadProgram({CPU::INST_AND_ABSX, 0x80, 0x44})
                .Write(0x4481, 0x17)
                .VerifyLogicalOpsOnRegister(4, LogicalOpsExecution(0xCC, 0x17, ECLOps), 4);
        }
        break;
        case ECLogicalOperations::EOR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::X, 1)
                .LoadProgram({CPU::INST_EOR_ABSX, 0x80, 0x44})
                .Write(0x4481, 0x17)
                .VerifyLogicalOpsOnRegister(4, LogicalOpsExecution(0xCC, 0x17, ECLOps), 4);
        }
        break;
        case ECLogicalOperations::OR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::X, 1)
                .LoadProgram({CPU::INST_ORA_ABSX, 0x80, 0x44})
                .Write(0x4481, 0x17)
                .VerifyLogicalOpsOnRegister(4, LogicalOpsExecution(0xCC, 0x17, ECLOps), 4);
        }
        break;
        }
    }

    static void TestLogicalOpsOnRegisterAbsoluteXPageBoundaryCrossing(ECLogicalOperations ECLOps)
    {
        switch (ECLOps)
        {
        case ECLogicalOperations::AND: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::X, 0xFF)
                .LoadProgram({CPU::INST_AND_ABSX, 0x02, 0x44}) // 0x4402
                .Write(0x4501, 0x17)                           // 0x4402 + 0xFF = 0x4501
                .VerifyLogicalOpsOnRegister(5, LogicalOpsExecution(0xCC, 0x17, ECLOps), 5);
        }
        break;
        case ECLogicalOperations::EOR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::X, 0xFF)
                .LoadProgram({CPU::INST_EOR_ABSX, 0x02, 0x44})
                .Write(0x4501, 0x17)
                .VerifyLogicalOpsOnRegister(5, LogicalOpsExecution(0xCC, 0x17, ECLOps), 5);
        }
        break;
        case ECLogicalOperations::OR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::X, 0xFF)
                .LoadProgram({CPU::INST_ORA_ABSX, 0x02, 0x44})
                .Write(0x4501, 0x17)
                .VerifyLogicalOpsOnRegister(5, LogicalOpsExecution(0xCC, 0x17, ECLOps), 5);
        }
        break;
        }
    }

    static void TestLogicalOpsOnRegisterAbsoluteY(ECLogicalOperations ECLOps)
    {
        switch (ECLOps)
        {
        case ECLogicalOperations::AND: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::Y, 1)
                .LoadProgram({CPU::INST_AND_ABSY, 0x80, 0x44})
                .Write(0x4481, 0x17)
                .VerifyLogicalOpsOnRegister(4, LogicalOpsExecution(0xCC, 0x17, ECLOps), 4);
        }
        break;
        case ECLogicalOperations::EOR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::Y, 1)
                .LoadProgram({CPU::INST_EOR_ABSY, 0x80, 0x44})
                .Write(0x4481, 0x17)
                .VerifyLogicalOpsOnRegister(4, LogicalOpsExecution(0xCC, 0x17, ECLOps), 4);
        }
        break;
        case ECLogicalOperations::OR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::Y, 1)
                .LoadProgram({CPU::INST_ORA_ABSY, 0x80, 0x44})
                .Write(0x4481, 0x17)
                .VerifyLogicalOpsOnRegister(4, LogicalOpsExecution(0xCC, 0x17, ECLOps), 4);
        }
        break;
        }
    }

    static void TestLogicalOpsOnRegisterAbsoluteYPageBoundaryCrossing(ECLogicalOperations ECLOps)
    {
        switch (ECLOps)
        {
        case ECLogicalOperations::AND: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::Y, 0xFF)
                .LoadProgram({CPU::INST_AND_ABSY, 0x02, 0x44}) // 0x4402
                .Write(0x4501, 0x17)                           // 0x4402 + 0xFF = 0x4501
                .VerifyLogicalOpsOnRegister(5, LogicalOpsExecution(0xCC, 0x17, ECLOps), 5);
        }
        break;
        case ECLogicalOperations::EOR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::Y, 0xFF)
                .LoadProgram({CPU::INST_EOR_ABSY, 0x02, 0x44})
                .Write(0x4501, 0x17)
                .VerifyLogicalOpsOnRegister(5, LogicalOpsExecution(0xCC, 0x17, ECLOps), 5);
        }
        break;
        case ECLogicalOperations::OR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::Y, 0xFF)
                .LoadProgram({CPU::INST_ORA_ABSY, 0x02, 0x44})
                .Write(0x4501, 0x17)
                .VerifyLogicalOpsOnRegister(5, LogicalOpsExecution(0xCC, 0x17, ECLOps), 5);
        }
        break;
        }
    }

    static void TestLogicalOpsOnRegisterIndexedIndirectX(ECLogicalOperations ECLOps)
    {
        switch (ECLOps)
        {
        case ECLogicalOperations::AND: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::X, 0x04)
                .LoadProgram({CPU::INST_AND_INDX, 0x02})
                .Write(0x0006, 0x00)
                .Write(0x0007, 0x80)
                .Write(0x8000, 0x41)
                .VerifyLogicalOpsOnRegister(6, LogicalOpsExecution(0xCC, 0x41, ECLOps), 6);
        }
        break;
        case ECLogicalOperations::EOR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::X, 0x04)
                .LoadProgram({CPU::INST_EOR_INDX, 0x02})
                .Write(0x0006, 0x00)
                .Write(0x0007, 0x80)
                .Write(0x8000, 0x41)
                .VerifyLogicalOpsOnRegister(6, LogicalOpsExecution(0xCC, 0x41, ECLOps), 6);
        }
        break;
        case ECLogicalOperations::OR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::X, 0x04)
                .LoadProgram({CPU::INST_ORA_INDX, 0x02})
                .Write(0x0006, 0x00)
                .Write(0x0007, 0x80)
                .Write(0x8000, 0x41)
                .VerifyLogicalOpsOnRegister(6, LogicalOpsExecution(0xCC, 0x41, ECLOps), 6);
        }
        break;
        }
    }

    static void TestLogicalOpsOnRegisterIndirectIndexedY(ECLogicalOperations ECLOps)
    {
        switch (ECLOps)
        {
        case ECLogicalOperations::AND: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::Y, 0x04)
                .LoadProgram({CPU::INST_AND_INDY, 0x02})
                .Write(0x0002, 0x00)
                .Write(0x0003, 0x80)
                .Write(0x8004, 0x41) // 0x8000 + 0x04
                .VerifyLogicalOpsOnRegister(5, LogicalOpsExecution(0xCC, 0x41, ECLOps), 5);
        }
        break;
        case ECLogicalOperations::EOR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::Y, 0x04)
                .LoadProgram({CPU::INST_EOR_INDY, 0x02})
                .Write(0x0002, 0x00)
                .Write(0x0003, 0x80)
                .Write(0x8004, 0x41)
                .VerifyLogicalOpsOnRegister(5, LogicalOpsExecution(0xCC, 0x41, ECLOps), 5);
        }
        break;
        case ECLogicalOperations::OR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::Y, 0x04)
                .LoadProgram({CPU::INST_ORA_INDY, 0x02})
                .Write(0x0002, 0x00)
                .Write(0x0003, 0x80)
                .Write(0x8004, 0x41)
                .VerifyLogicalOpsOnRegister(5, LogicalOpsExecution(0xCC, 0x41, ECLOps), 5);
        }
        break;
        }
    }

    static void TestLogicalOpsOnRegisterIndirectIndexedYPageBoundaryCrossing(ECLogicalOperations ECLOps)
    {
        switch (ECLOps)
        {
        case ECLogicalOperations::AND: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::Y, 0xFF)
                .LoadProgram({CPU::INST_AND_INDY, 0x02})
                .Write(0x0002, 0x02)
                .Write(0x0003, 0x80)
                .Write(0x8101, 0x41) // 0x8002 + 0xFF
                .VerifyLogicalOpsOnRegister(6, LogicalOpsExecution(0xCC, 0x41, ECLOps), 6);
        }
        break;
        case ECLogicalOperations::EOR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::Y, 0xFF)
                .LoadProgram({CPU::INST_EOR_INDY, 0x02})
                .Write(0x0002, 0x02)
                .Write(0x0003, 0x80)
                .Write(0x8101, 0x41)
                .VerifyLogicalOpsOnRegister(6, LogicalOpsExecution(0xCC, 0x41, ECLOps), 6);
        }
        break;
        case ECLogicalOperations::OR: {
            M6502LogicalOperationTests{}
                .SetRegister(&CPU::A, 0xCC)
                .SetRegister(&CPU::Y, 0xFF)
                .LoadProgram({CPU::INST_ORA_INDY, 0x02})
                .Write(0x0002, 0x02)
                .Write(0x0003, 0x80)
                .Write(0x8101, 0x41)
                .VerifyLogicalOpsOnRegister(6, LogicalOpsExecution(0xCC, 0x41, ECLOps), 6);
        }
        break;
        }
    }

    static void TestBitZeroPage()
    {
        M6502LogicalOperationTests{}
            .SetRegister(&CPU::A, 0xCC)
            .LoadProgram({CPU::INST_BIT_ZRP, 0x42})
            .Write(0x42, 0xCC)
            .VerifyBitTest(3, 0xCC, 3);
    }

    // Test if Bit 6 and 7 will be 0
    static void TestBitZeroPageResultingZero()
    {
        M6502LogicalOperationTests{}
            .SetRegister(&CPU::A, 0xCC)
            .LoadProgram({CPU::INST_BIT_ZRP, 0x42})
            .Write(0x42, 0x33)
            .VerifyBitTest(3, 0x33, 3);
    }

    // Test if Bit 6 and 7 will be 1
    static void TestBitZeroPageInversed()
    {
        M6502LogicalOperationTests{}
            .SetRegister(&CPU::A, 0x33)
            .LoadProgram({CPU::INST_BIT_ZRP, 0x42})
            .Write(0x42, 0xCC)
            .VerifyBitTest(3, 0xCC, 3);
    }

    static void TestBitZeroPageOnlyBit6()
    {
        M6502LogicalOperationTests{}
            .LoadProgram({CPU::INST_BIT_ZRP, 0x42})
            .Write(0x42, 0b01000000)
            .VerifyBitTest(3, 0b01000000, 3);
    }

    static void TestBitZeroPageOnlyBit7()
    {
        M6502LogicalOperationTests{}
            .LoadProgram({CPU::INST_BIT_ZRP, 0x42})
            .Write(0x42, 0b10000000)
            .VerifyBitTest(3, 0b10000000, 3);
    }

    static void TestBitAbsolute()
    {
        M6502LogicalOperationTests{}
            .SetRegister(&CPU::A, 0xCC)
            .LoadProgram({CPU::INST_BIT_ABS, 0x00, 0x80})
            .Write(0x8000, 0xCC)
            .VerifyBitTest(4, 0xCC, 4);
    }

    // Test if Bit 6 and 7 will be 0
    static void TestBitAbsoluteResultingZero()
    {
        M6502LogicalOperationTests{}
            .SetRegister(&CPU::A, 0xCC)
            .LoadProgram({CPU::INST_BIT_ABS, 0x00, 0x80})
            .Write(0x8000, 0x33)
            .VerifyBitTest(4, 0x33, 4);
    }

    // Test if Bit 6 and 7 will be 1
    static void TestBitAbsoluteInversed()
    {
        M6502LogicalOperationTests{}
            .SetRegister(&CPU::A, 0x33)
            .LoadProgram({CPU::INST_BIT_ABS, 0x00, 0x80})
            .Write(0x8000, 0xCC)
            .VerifyBitTest(4, 0xCC, 4);
    }

    static void TestBitAbsoluteOnlyBit6()
    {
        M6502LogicalOperationTests{}
            .LoadProgram({CPU::INST_BIT_ABS, 0x00, 0x80})
            .Write(0x8000, 0b01000000)
            .VerifyBitTest(4, 0b01000000, 4);
    }

    static void TestBitAbsoluteOnlyBit7()
    {
        M6502LogicalOperationTests{}
            .LoadProgram({CPU::INST_BIT_ABS, 0x00, 0x80})
            .Write(0x8000, 0b10000000)
            .VerifyBitTest(4, 0b10000000, 4);
    }

    static void TestLoadingActualProgram001()
    {
        M6502LogicalOperationTests test;
        test.MyCPU.LoadProgram(Prog, test.bar);

        // Verify if the program is in memory correctly
        REQUIRE(test.bar[0x0FFF] == 0x0);
        REQUIRE(test.bar[0x1000] == 0xA9);
        REQUIRE(test.bar[0x1001] == 0xFF);
        REQUIRE(test.bar[0x1002] == 0x85);
        //....
        REQUIRE(test.bar[0x1009] == 0x4C);
        REQUIRE(test.bar[0x100A] == 0x02);
        REQUIRE(test.bar[0x100B] == 0x10);
        REQUIRE(test.bar[0x100C] == 0x0); // End
    }

    static void TestExecutingActualProgram001()
    {
        M6502LogicalOperationTests test;

        // After I have loaded the program in, the program counter needs to be set to the place that I want to start the
        // execution
        Word StartAddress{test.MyCPU.LoadProgram(Prog, test.bar)};
        test.MyCPU.PC = StartAddress;

        for (std::int32_t Clock{1000}; Clock > 0;)
        {
            Clock -= test.MyCPU.Execute(1, test.bar);
            // test.MyCPU.PrintStatus();
        }
    }
};

TEST_CASE("AND Immediate Mode", "[ANDIM]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterImmediate(ECLogicalOperations::AND);
}

TEST_CASE("ORA Immediate Mode", "[ORAIM]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterImmediate(ECLogicalOperations::OR);
}

TEST_CASE("EOR Immediate Mode", "[EORIM]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterImmediate(ECLogicalOperations::EOR);
}

// Zero Page
TEST_CASE("AND Zero Page Mode", "[ANDZRP]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterZeroPage(ECLogicalOperations::AND);
}

TEST_CASE("ORA Zero Page Mode", "[ORAZRP]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterZeroPage(ECLogicalOperations::OR);
}

TEST_CASE("EOR Zero Page Mode", "[EORZRP]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterZeroPage(ECLogicalOperations::EOR);
}

// Zero Page Indexed X
TEST_CASE("AND Zero Page X Mode", "[ANDZRPX]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterZeroPageIndexed(ECLogicalOperations::AND);
}

TEST_CASE("ORA Zero Page X Mode", "[ORAZRPX]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterZeroPageIndexed(ECLogicalOperations::OR);
}

TEST_CASE("EOR Zero Page X Mode", "[EORZRPX]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterZeroPageIndexed(ECLogicalOperations::EOR);
}

TEST_CASE("AND Zero Page X Wrapping Around Mode", "[ANDZRPXWA]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterZeroPageIndexed(ECLogicalOperations::AND, true);
}

TEST_CASE("ORA Zero Page X Wrapping Around Mode", "[ORAZRPXWA]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterZeroPageIndexed(ECLogicalOperations::OR, true);
}

TEST_CASE("EOR Zero Page X Wrapping Around Mode", "[EORZRPXWA]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterZeroPageIndexed(ECLogicalOperations::EOR, true);
}

// Absolute
TEST_CASE("AND Absolute Mode", "[ANDABS]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterAbsolute(ECLogicalOperations::AND);
}

TEST_CASE("ORA Absolute Mode", "[ORAABS]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterAbsolute(ECLogicalOperations::OR);
}

TEST_CASE("EOR Absolute Mode", "[EORABS]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterAbsolute(ECLogicalOperations::EOR);
}

// Absolute Indexed X
TEST_CASE("AND Absolute X Mode", "[ANDABSX]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterAbsoluteX(ECLogicalOperations::AND);
}

TEST_CASE("ORA Absolute X Mode", "[ORAABSX]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterAbsoluteX(ECLogicalOperations::OR);
}

TEST_CASE("EOR Absolute X Mode", "[EORABSX]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterAbsoluteX(ECLogicalOperations::EOR);
}

TEST_CASE("AND Absolute X Page Boundary Crossing", "[ANDABSXPBC]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterAbsoluteXPageBoundaryCrossing(ECLogicalOperations::AND);
}

TEST_CASE("ORA Absolute X Page Boundary Crossing", "[ORAABSXPBC]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterAbsoluteXPageBoundaryCrossing(ECLogicalOperations::OR);
}

TEST_CASE("EOR Absolute X Page Boundary Crossing", "[EORABSXPBC]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterAbsoluteXPageBoundaryCrossing(ECLogicalOperations::EOR);
}

// Absolute Indexed Y
TEST_CASE("AND Absolute Y Mode", "[ANDABSY]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterAbsoluteY(ECLogicalOperations::AND);
}

TEST_CASE("ORA Absolute Y Mode", "[ORAABSY]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterAbsoluteY(ECLogicalOperations::OR);
}

TEST_CASE("EOR Absolute Y Mode", "[EORABSY]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterAbsoluteY(ECLogicalOperations::EOR);
}

TEST_CASE("AND Absolute Y Page Boundary Crossing", "[ANDABSYPBC]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterAbsoluteYPageBoundaryCrossing(ECLogicalOperations::AND);
}

TEST_CASE("ORA Absolute Y Page Boundary Crossing", "[ORAABSYPBC]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterAbsoluteYPageBoundaryCrossing(ECLogicalOperations::OR);
}

TEST_CASE("EOR Absolute Y Page Boundary Crossing", "[EORABSYPBC]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterAbsoluteYPageBoundaryCrossing(ECLogicalOperations::EOR);
}

// Indexed Indirect X
TEST_CASE("AND Indexed Indirect X Mode", "[ANDINDX]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterIndexedIndirectX(ECLogicalOperations::AND);
}

TEST_CASE("ORA Indexed Indirect X Mode", "[ORAINDX]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterIndexedIndirectX(ECLogicalOperations::OR);
}

TEST_CASE("EOR Indexed Indirect X Mode", "[EORINDX]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterIndexedIndirectX(ECLogicalOperations::EOR);
}

// Indirect Indexed Y
TEST_CASE("AND Indirect Indexed Y Mode", "[ANDINDY]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterIndirectIndexedY(ECLogicalOperations::AND);
}

TEST_CASE("ORA Indirect Indexed Y Mode", "[ORAINDY]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterIndirectIndexedY(ECLogicalOperations::OR);
}

TEST_CASE("EOR Indirect Indexed Y Mode", "[EORINDY]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterIndirectIndexedY(ECLogicalOperations::EOR);
}

TEST_CASE("AND Indirect Indexed Y Page Boundary Crossing", "[ANDINDYPBC]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterIndirectIndexedYPageBoundaryCrossing(ECLogicalOperations::AND);
}

TEST_CASE("ORA Indirect Indexed Y Page Boundary Crossing", "[ORAINDYPBC]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterIndirectIndexedYPageBoundaryCrossing(ECLogicalOperations::OR);
}

TEST_CASE("EOR Indirect Indexed Y Page Boundary Crossing", "[EORINDYPBC]")
{
    M6502LogicalOperationTests::TestLogicalOpsOnRegisterIndirectIndexedYPageBoundaryCrossing(ECLogicalOperations::EOR);
}

TEST_CASE("BIT Zero Page Mode", "[BITZRP]")
{
    M6502LogicalOperationTests::TestBitZeroPage();
}

TEST_CASE("BIT Zero Page Mode Resulting Zero", "[BITZRPRZ]")
{
    M6502LogicalOperationTests::TestBitZeroPageResultingZero();
}

TEST_CASE("BIT Zero Page Mode Resulting One for Bit 6 & 7", "[BITZRPIV]")
{
    M6502LogicalOperationTests::TestBitZeroPageInversed();
}

TEST_CASE("BIT Zero Page Mode Only Bit 6", "[BITZRPO6]")
{
    M6502LogicalOperationTests::TestBitZeroPageOnlyBit6();
}

TEST_CASE("BIT Zero Page Mode Only Bit 7", "[BITZRPO7]")
{
    M6502LogicalOperationTests::TestBitZeroPageOnlyBit7();
}

TEST_CASE("BIT Absolute Mode", "[BITABS]")
{
    M6502LogicalOperationTests::TestBitAbsolute();
}

TEST_CASE("BIT Absolute Mode Resulting Zero", "[BITABSRZ]")
{
    M6502LogicalOperationTests::TestBitAbsoluteResultingZero();
}

TEST_CASE("BIT Absolute Mode Resulting One for Bit 6 & 7", "[BITABSIV]")
{
    M6502LogicalOperationTests::TestBitAbsoluteInversed();
}

TEST_CASE("BIT Absolute Mode Only Bit 6", "[BITABSO6]")
{
    M6502LogicalOperationTests::TestBitAbsoluteOnlyBit6();
}

TEST_CASE("BIT Absolute Mode Only Bit 7", "[BITABSO7]")
{
    M6502LogicalOperationTests::TestBitAbsoluteOnlyBit7();
}

TEST_CASE("Load actual program 1 into correct area of memory", "[LAP1]")
{
    M6502LogicalOperationTests::TestLoadingActualProgram001();
}

TEST_CASE("Run actual program 1", "[RAP1]")
{
    M6502LogicalOperationTests::TestExecutingActualProgram001();
}