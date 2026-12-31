module;

module cpu;

import std;

namespace MOS6502
{
void CPU::Reset(Memory &Mbar)
{
    PC = 0xFFFC;
    SP = 0xFF;
    Flag.C = Flag.Z = Flag.I = Flag.D = Flag.B = Flag.V = Flag.N = 0;
    A = X = Y = 0;
    Mbar.init();
}

Byte CPU::FetchByte(std::int32_t &NumofCycles, const Memory &Mbar)
{
    Byte Data{Mbar[PC]};
    PC++;
    NumofCycles--;
    return Data;
}

Word CPU::FetchWord(std::int32_t &NumofCycles, const Memory &Mbar)
{
    Word Data{Mbar[PC]};
    PC++;

    Data |= (Mbar[PC] << 8);
    PC++;
    NumofCycles -= 2;

    return Data;
}

Byte CPU::ReadByte(std::int32_t &NumOfCycles, Word Address, const Memory &Mbar)
{
    Byte Data{Mbar[Address]};
    NumOfCycles--;
    return Data;
}

Word CPU::ReadWord(std::int32_t &NumOfCycles, Word Address, const Memory &Mbar)
{
    Byte LSB{ReadByte(NumOfCycles, Address, Mbar)};     // Lower Byte
    Byte HSB{ReadByte(NumOfCycles, Address + 1, Mbar)}; // Higher Byte

    return LSB | (HSB << 8);
}

// Write 1 byte to memory
void CPU::WriteByte(Byte Value, std::int32_t &NumOfCycles, Word Address, Memory &Mbar)
{
    Mbar[Address] = Value;
    NumOfCycles--;
}

// Write 2 bytes to memory
void CPU::WriteWord(Word Value, std::int32_t &NumOfCycles, Word Address, Memory &Mbar)
{
    Mbar[Address] = Value & 0xFF;
    Mbar[Address + 1] = (Value >> 8);
    NumOfCycles -= 2;
}

// Promoting the Stack Pointer to a full 16-Bit Address(1st page)
Word CPU::SPToAddress() const
{
    return 0x100 | SP;
}

void CPU::PushPCToStack(std::int32_t &NumOfCycles, Memory &Mbar)
{
    // Push the Program Counter - 1 onto the stack.
    WriteWord(PC - 1, NumOfCycles, SPToAddress() - 1, Mbar);
    SP -= 2;
}

void CPU::PushByteOntoStack(Byte Value, std::int32_t &NumOfCycles, Memory &Mbar)
{
    const Word SPAddressToWord{SPToAddress()};
    Mbar[SPAddressToWord] = Value;
    NumOfCycles--;
    SP--;
    NumOfCycles--;
}

Byte CPU::PopByteFromStack(std::int32_t &NumOfCycles, Memory &Mbar)
{
    SP++;
    const Word SPAddressToWord{SPToAddress()};
    Byte Value{Mbar[SPAddressToWord]};
    NumOfCycles -= 3;
    return Value;
}

Word CPU::PopWordFromStack(std::int32_t &NumOfCycles, Memory &Mbar)
{
    Word ExtractedValueFromStack{ReadWord(NumOfCycles, SPToAddress() + 1, Mbar)};
    SP += 2;
    NumOfCycles--;
    return ExtractedValueFromStack;
}

void CPU::SetZeroAndNegativeFlags(Byte RegisterToSet)
{
    Flag.Z = (RegisterToSet == 0);
    Flag.N = (RegisterToSet & 0b10000000) >> 7;
}

Word CPU::AddrZeroPage(std::int32_t &NumOfCycles, const Memory &Mbar)
{
    Byte ZeroPageAddress{FetchByte(NumOfCycles, Mbar)};
    return ZeroPageAddress;
}

Word CPU::AddrZeroPageX(std::int32_t &NumOfCycles, const Memory &Mbar)
{
    Byte ZeroPageAddress{FetchByte(NumOfCycles, Mbar)};
    ZeroPageAddress += X;
    NumOfCycles--;
    return ZeroPageAddress;
}

Word CPU::AddrZeroPageY(std::int32_t &NumOfCycles, const Memory &Mbar)
{
    Byte ZeroPageAddress{FetchByte(NumOfCycles, Mbar)};
    ZeroPageAddress += Y;
    NumOfCycles--;
    return ZeroPageAddress;
}

Word CPU::AddrAbs(std::int32_t &NumOfCycles, const Memory &Mbar)
{
    Word AbsoluteAddress{FetchWord(NumOfCycles, Mbar)};
    return AbsoluteAddress;
}

Word CPU::AddrAbsX(std::int32_t &NumOfCycles, const Memory &Mbar)
{
    Word AbsoluteAddress{FetchWord(NumOfCycles, Mbar)};
    Word AbsoluteAddressX = AbsoluteAddress + X;
    if (AbsoluteAddressX - AbsoluteAddress >= 0xFF)
    {
        NumOfCycles--;
    }
    return AbsoluteAddressX;
}

Word CPU::AddrAbsX_AlwaysExtra1(std::int32_t &NumOfCycles, const Memory &Mbar)
{
    Word AbsoluteAddress{FetchWord(NumOfCycles, Mbar)};
    Word AbsoluteAddressX = AbsoluteAddress + X;
    NumOfCycles--;
    return AbsoluteAddressX;
}

Word CPU::AddrAbsY(std::int32_t &NumOfCycles, const Memory &Mbar)
{
    Word AbsoluteAddress{FetchWord(NumOfCycles, Mbar)};
    Word AbsoluteAddressY = AbsoluteAddress + Y;
    if (AbsoluteAddressY - AbsoluteAddress >= 0xFF)
    {
        NumOfCycles--;
    }
    return AbsoluteAddressY;
}

Word CPU::AddrAbsY_AlwaysExtra1(std::int32_t &NumOfCycles, const Memory &Mbar)
{
    Word AbsoluteAddress{FetchWord(NumOfCycles, Mbar)};
    Word AbsoluteAddressY = AbsoluteAddress + Y;
    NumOfCycles--;
    return AbsoluteAddressY;
}

Word CPU::AddrIndexedIndirectX(std::int32_t &NumOfCycles, const Memory &Mbar)
{
    Byte ZeroPageAddress{FetchByte(NumOfCycles, Mbar)};
    ZeroPageAddress += X;
    NumOfCycles--;
    Word ActualAddress{ReadWord(NumOfCycles, ZeroPageAddress, Mbar)};
    return ActualAddress;
}

Word CPU::AddrIndirectIndexedY(std::int32_t &NumOfCycles, const Memory &Mbar)
{
    Byte ZeroPageAddress{FetchByte(NumOfCycles, Mbar)};
    Word ActualAddress{ReadWord(NumOfCycles, ZeroPageAddress, Mbar)};
    Word ActualAddressY = ActualAddress + Y;
    if (ActualAddressY - ActualAddress >= 0xFF)
    {
        NumOfCycles--;
    }
    return ActualAddressY;
}

Word CPU::AddrIndirectIndexedY_AlwaysExtra1(std::int32_t &NumOfCycles, const Memory &Mbar)
{
    Byte ZeroPageAddress{FetchByte(NumOfCycles, Mbar)};
    Word ActualAddress{ReadWord(NumOfCycles, ZeroPageAddress, Mbar)};
    Word ActualAddressY = ActualAddress + Y;
    NumOfCycles--;
    return ActualAddressY;
}

// Return the number of cycles that were used
std::int32_t CPU::Execute(std::int32_t NumOfCycles, Memory &Mbar)
{
    // Load a Register using the value from the memory address.
    auto LoadRegister = [&NumOfCycles, &Mbar, this](Word Address, std::same_as<Byte> auto &Register) noexcept {
        Register = ReadByte(NumOfCycles, Address, Mbar);
        SetZeroAndNegativeFlags(Register);
    };

    // Do logical operations on the A Register using the value from the memory address.
    auto LogicalOP = [&NumOfCycles, &Mbar, this](Word Address, auto Operation) noexcept {
        A = Operation(A, ReadByte(NumOfCycles, Address, Mbar));
        SetZeroAndNegativeFlags(A);
    };

    const std::int32_t CyclesRequested(NumOfCycles);
    while (NumOfCycles > 0)
    {
        Byte Instruction{FetchByte(NumOfCycles, Mbar)};
        switch (Instruction)
        {
        case INST_AND_IMM: {
            A &= FetchByte(NumOfCycles, Mbar);
            SetZeroAndNegativeFlags(A);
        }
        break;

        case INST_EOR_IMM: {
            A ^= FetchByte(NumOfCycles, Mbar);
            SetZeroAndNegativeFlags(A);
        }
        break;

        case INST_ORA_IMM: {
            A |= FetchByte(NumOfCycles, Mbar);
            SetZeroAndNegativeFlags(A);
        }
        break;

        case INST_AND_ZRP: {
            Word Address{AddrZeroPage(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_and<>());
        }
        break;

        case INST_EOR_ZRP: {
            Word Address{AddrZeroPage(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_xor<>());
        }
        break;

        case INST_ORA_ZRP: {
            Word Address{AddrZeroPage(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_or<>());
        }
        break;

        case INST_AND_ZRPX: {
            Word Address{AddrZeroPageX(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_and<>());
        }
        break;

        case INST_EOR_ZRPX: {
            Word Address{AddrZeroPageX(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_xor<>());
        }
        break;

        case INST_ORA_ZRPX: {
            Word Address{AddrZeroPageX(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_or<>());
        }
        break;

        case INST_AND_ABS: {
            Word Address{AddrAbs(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_and<>());
        }
        break;

        case INST_EOR_ABS: {
            Word Address{AddrAbs(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_xor<>());
        }
        break;

        case INST_ORA_ABS: {
            Word Address{AddrAbs(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_or<>());
        }
        break;

        case INST_AND_ABSX: {
            Word Address{AddrAbsX(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_and<>());
        }
        break;

        case INST_EOR_ABSX: {
            Word Address{AddrAbsX(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_xor<>());
        }
        break;

        case INST_ORA_ABSX: {
            Word Address{AddrAbsX(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_or<>());
        }
        break;

        case INST_AND_ABSY: {
            Word Address{AddrAbsY(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_and<>());
        }
        break;

        case INST_EOR_ABSY: {
            Word Address{AddrAbsY(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_xor<>());
        }
        break;

        case INST_ORA_ABSY: {
            Word Address{AddrAbsY(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_or<>());
        }
        break;

        case INST_AND_INDX: {
            Word Address{AddrIndexedIndirectX(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_and<>());
        }
        break;

        case INST_EOR_INDX: {
            Word Address{AddrIndexedIndirectX(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_xor<>());
        }
        break;

        case INST_ORA_INDX: {
            Word Address{AddrIndexedIndirectX(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_or<>());
        }
        break;

        case INST_AND_INDY: {
            Word Address{AddrIndirectIndexedY(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_and<>());
        }
        break;

        case INST_EOR_INDY: {
            Word Address{AddrIndirectIndexedY(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_xor<>());
        }
        break;

        case INST_ORA_INDY: {
            Word Address{AddrIndirectIndexedY(NumOfCycles, Mbar)};
            LogicalOP(Address, std::bit_or<>());
        }
        break;

        case INST_BIT_ZRP: {
            Word Address{AddrZeroPage(NumOfCycles, Mbar)};
            Byte MemoryValue{ReadByte(NumOfCycles, Address, Mbar)};
            Flag.Z = !(A & MemoryValue);
            Flag.N = ((MemoryValue & NegativeBM) >> 7);
            Flag.V = ((MemoryValue & OverflowBM) >> 6);
        }
        break;

        case INST_BIT_ABS: {
            Word Address{AddrAbs(NumOfCycles, Mbar)};
            Byte MemoryValue{ReadByte(NumOfCycles, Address, Mbar)};
            Flag.Z = !(A & MemoryValue);
            Flag.N = ((MemoryValue & NegativeBM) >> 7);
            Flag.V = ((MemoryValue & OverflowBM) >> 6);
        }
        break;

        case INST_LDA_IMM: {
            A = FetchByte(NumOfCycles, Mbar);
            SetZeroAndNegativeFlags(A);
        }
        break;

        case INST_LDX_IMM: {
            X = FetchByte(NumOfCycles, Mbar);
            SetZeroAndNegativeFlags(X);
        }
        break;

        case INST_LDY_IMM: {
            Y = FetchByte(NumOfCycles, Mbar);
            SetZeroAndNegativeFlags(Y);
        }
        break;

        case INST_LDA_ZRP: {
            Word Address{AddrZeroPage(NumOfCycles, Mbar)};
            LoadRegister(Address, A);
        }
        break;

        case INST_LDX_ZRP: {
            Word Address{AddrZeroPage(NumOfCycles, Mbar)};
            LoadRegister(Address, X);
        }
        break;

        case INST_LDY_ZRP: {
            Word Address{AddrZeroPage(NumOfCycles, Mbar)};
            LoadRegister(Address, Y);
        }
        break;

        case INST_LDA_ZRPX: {
            Word Address{AddrZeroPageX(NumOfCycles, Mbar)};
            LoadRegister(Address, A);
        }
        break;

        case INST_LDY_ZRPX: {
            Word Address{AddrZeroPageX(NumOfCycles, Mbar)};
            LoadRegister(Address, Y);
        }
        break;

        case INST_LDX_ZRPY: {
            Word Address{AddrZeroPageY(NumOfCycles, Mbar)};
            LoadRegister(Address, X);
        }
        break;

        case INST_LDA_ABS: {
            Word Address{AddrAbs(NumOfCycles, Mbar)};
            LoadRegister(Address, A);
        }
        break;

        case INST_LDX_ABS: {
            Word Address{AddrAbs(NumOfCycles, Mbar)};
            LoadRegister(Address, X);
        }
        break;

        case INST_LDY_ABS: {
            Word Address{AddrAbs(NumOfCycles, Mbar)};
            LoadRegister(Address, Y);
        }
        break;

        case INST_LDA_ABSX: {
            Word Address{AddrAbsX(NumOfCycles, Mbar)};
            LoadRegister(Address, A);
        }
        break;

        case INST_LDY_ABSX: {
            Word Address{AddrAbsX(NumOfCycles, Mbar)};
            LoadRegister(Address, Y);
        }
        break;

        case INST_LDA_ABSY: {
            Word Address{AddrAbsY(NumOfCycles, Mbar)};
            LoadRegister(Address, A);
        }
        break;

        case INST_LDX_ABSY: {
            Word Address{AddrAbsY(NumOfCycles, Mbar)};
            LoadRegister(Address, X);
        }
        break;

        case INST_LDA_INDX: {
            Word Address{AddrIndexedIndirectX(NumOfCycles, Mbar)};
            LoadRegister(Address, A);
        }
        break;

        case INST_LDA_INDY: {
            Word Address{AddrIndirectIndexedY(NumOfCycles, Mbar)};
            LoadRegister(Address, A);
        }
        break;

        case INST_STA_ZRP: {
            Word Address{AddrZeroPage(NumOfCycles, Mbar)};
            WriteByte(A, NumOfCycles, Address, Mbar);
        }
        break;

        case INST_STA_ZRPX: {
            Word Address{AddrZeroPageX(NumOfCycles, Mbar)};
            WriteByte(A, NumOfCycles, Address, Mbar);
        }
        break;

        case INST_STA_ABS: {
            Word Address{AddrAbs(NumOfCycles, Mbar)};
            WriteByte(A, NumOfCycles, Address, Mbar);
        }
        break;

        case INST_STA_ABSX: {
            Word Address{AddrAbsX_AlwaysExtra1(NumOfCycles, Mbar)};
            WriteByte(A, NumOfCycles, Address, Mbar);
        }
        break;

        case INST_STA_ABSY: {
            Word Address{AddrAbsY_AlwaysExtra1(NumOfCycles, Mbar)};
            WriteByte(A, NumOfCycles, Address, Mbar);
        }
        break;

        case INST_STA_INDX: {
            Word Address{AddrIndexedIndirectX(NumOfCycles, Mbar)};
            WriteByte(A, NumOfCycles, Address, Mbar);
        }
        break;

        case INST_STA_INDY: {
            Word Address{AddrIndirectIndexedY_AlwaysExtra1(NumOfCycles, Mbar)};
            WriteByte(A, NumOfCycles, Address, Mbar);
        }
        break;

        case INST_STX_ZRP: {
            Word Address{AddrZeroPage(NumOfCycles, Mbar)};
            WriteByte(X, NumOfCycles, Address, Mbar);
        }
        break;

        case INST_STX_ZRPY: {
            Word Address{AddrZeroPageY(NumOfCycles, Mbar)};
            WriteByte(X, NumOfCycles, Address, Mbar);
        }
        break;

        case INST_STX_ABS: {
            Word Address{AddrAbs(NumOfCycles, Mbar)};
            WriteByte(X, NumOfCycles, Address, Mbar);
        }
        break;

        case INST_STY_ZRP: {
            Word Address{AddrZeroPage(NumOfCycles, Mbar)};
            WriteByte(Y, NumOfCycles, Address, Mbar);
        }
        break;

        case INST_STY_ZRPX: {
            Word Address{AddrZeroPageX(NumOfCycles, Mbar)};
            WriteByte(Y, NumOfCycles, Address, Mbar);
        }
        break;

        case INST_STY_ABS: {
            Word Address{AddrAbs(NumOfCycles, Mbar)};
            WriteByte(Y, NumOfCycles, Address, Mbar);
        }
        break;

        case INST_JSR: {
            Word SubroutineAddress{FetchWord(NumOfCycles, Mbar)};
            PushPCToStack(NumOfCycles, Mbar);
            PC = SubroutineAddress;
            NumOfCycles--;
        }
        break;

        case INST_RTS: {
            Word ReturnAddress{PopWordFromStack(NumOfCycles, Mbar)};
            PC = ReturnAddress + 1;
            NumOfCycles -= 2;
        }
        break;

        case INST_JMP_ABS: {
            Word Address{AddrAbs(NumOfCycles, Mbar)};
            PC = Address;
        }
        break;

        case INST_JMP_IND: {
            // How virtual function works : Pointed to a pointer which is what I had, and then set.
            Word Address{AddrAbs(NumOfCycles, Mbar)};
            Address = ReadWord(NumOfCycles, Address, Mbar);
            PC = Address;
        }
        break;

        case INST_TSX: {
            X = SP;
            NumOfCycles--;
            SetZeroAndNegativeFlags(X);
        }
        break;

        case INST_TXS: {
            SP = X;
            NumOfCycles--;
        }
        break;

        case INST_PHA: {
            PushByteOntoStack(A, NumOfCycles, Mbar);
        }
        break;

        case INST_PHP: {
            PushByteOntoStack(CPS, NumOfCycles, Mbar);
        }
        break;

        case INST_PLA: {
            A = PopByteFromStack(NumOfCycles, Mbar);
            SetZeroAndNegativeFlags(A);
        }
        break;

        case INST_PLP: {
            CPS = PopByteFromStack(NumOfCycles, Mbar);
        }
        break;

        case INST_TAX: {
            X = A;
            NumOfCycles--;
            SetZeroAndNegativeFlags(X);
        }
        break;

        case INST_TAY: {
            Y = A;
            NumOfCycles--;
            SetZeroAndNegativeFlags(Y);
        }
        break;

        case INST_TXA: {
            A = X;
            NumOfCycles--;
            SetZeroAndNegativeFlags(A);
        }
        break;

        case INST_TYA: {
            A = Y;
            NumOfCycles--;
            SetZeroAndNegativeFlags(A);
        }
        break;

        case INST_INX: {
            X++;
            NumOfCycles--;
            SetZeroAndNegativeFlags(X);
        }
        break;

        case INST_INY: {
            Y++;
            NumOfCycles--;
            SetZeroAndNegativeFlags(Y);
        }
        break;

        case INST_DEY: {
            Y--;
            NumOfCycles--;
            SetZeroAndNegativeFlags(Y);
        }
        break;

        case INST_DEX: {
            X--;
            NumOfCycles--;
            SetZeroAndNegativeFlags(X);
        }
        break;

        case INST_DEC_ZRP: {
            Word Address{AddrZeroPage(NumOfCycles, Mbar)};
            Byte Value{ReadByte(NumOfCycles, Address, Mbar)};
            Value--;
            NumOfCycles--;
            WriteByte(Value, NumOfCycles, Address, Mbar);
            SetZeroAndNegativeFlags(Value);
        }
        break;

        case INST_DEC_ZRPX: {
            Word Address{AddrZeroPageX(NumOfCycles, Mbar)};
            Byte Value{ReadByte(NumOfCycles, Address, Mbar)};
            Value--;
            NumOfCycles--;
            WriteByte(Value, NumOfCycles, Address, Mbar);
            SetZeroAndNegativeFlags(Value);
        }
        break;

        case INST_DEC_ABS: {
            Word Address{AddrAbs(NumOfCycles, Mbar)};
            Byte Value{ReadByte(NumOfCycles, Address, Mbar)};
            Value--;
            NumOfCycles--;
            WriteByte(Value, NumOfCycles, Address, Mbar);
            SetZeroAndNegativeFlags(Value);
        }
        break;

        case INST_DEC_ABSX: {
            Word Address{AddrAbsX_AlwaysExtra1(NumOfCycles, Mbar)};
            Byte Value{ReadByte(NumOfCycles, Address, Mbar)};
            Value--;
            NumOfCycles--;
            WriteByte(Value, NumOfCycles, Address, Mbar);
            SetZeroAndNegativeFlags(Value);
        }
        break;

        case INST_INC_ZRP: {
            Word Address{AddrZeroPage(NumOfCycles, Mbar)};
            Byte Value{ReadByte(NumOfCycles, Address, Mbar)};
            Value++;
            NumOfCycles--;
            WriteByte(Value, NumOfCycles, Address, Mbar);
            SetZeroAndNegativeFlags(Value);
        }
        break;

        case INST_INC_ZRPX: {
            Word Address{AddrZeroPageX(NumOfCycles, Mbar)};
            Byte Value{ReadByte(NumOfCycles, Address, Mbar)};
            Value++;
            NumOfCycles--;
            WriteByte(Value, NumOfCycles, Address, Mbar);
            SetZeroAndNegativeFlags(Value);
        }
        break;

        case INST_INC_ABS: {
            Word Address{AddrAbs(NumOfCycles, Mbar)};
            Byte Value{ReadByte(NumOfCycles, Address, Mbar)};
            Value++;
            NumOfCycles--;
            WriteByte(Value, NumOfCycles, Address, Mbar);
            SetZeroAndNegativeFlags(Value);
        }
        break;

        case INST_INC_ABSX: {
            Word Address{AddrAbsX_AlwaysExtra1(NumOfCycles, Mbar)};
            Byte Value{ReadByte(NumOfCycles, Address, Mbar)};
            Value++;
            NumOfCycles--;
            WriteByte(Value, NumOfCycles, Address, Mbar);
            SetZeroAndNegativeFlags(Value);
        }
        break;

        default:
            [[unlikely]]
            {
                std::println("Unable to handle instruction: {:#04X}", Instruction);
                throw std::runtime_error(std::format("Illegal Instruction {:#04X} Detected!", Instruction));
            }
            break;
        }
    }
    const std::int32_t NumOfCyclesUsed(CyclesRequested - NumOfCycles);
    return NumOfCyclesUsed;
}

Word CPU::LoadProgram(std::span<MOS6502::Byte> Program, Memory &Mbar) const
{
    Word LoadAddress{};
    if (!Program.empty() && Program.size() > 2)
    {
        size_t At{};
        const Byte LSB{Program[At++]};
        const Byte HSB{Program[At++]};
        LoadAddress = static_cast<Word>(LSB | (HSB << 8));
        Mbar.LoadCode(LoadAddress, Program.subspan(2));
    }
    return LoadAddress;
}

void CPU::PrintStatus() const
{
    std::println("A: {:02X} X: {:02X} Y: {:02X}", A, X, Y);
    std::println("PC: {:04X} SP: {:04X}", PC, SP);
    std::println("CPS: {:08b}", CPS);
}

} // namespace MOS6502