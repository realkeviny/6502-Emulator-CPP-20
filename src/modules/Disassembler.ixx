module;

export module disassembler;

import std;

export {
    enum class AddressMode : std::uint8_t
    {
        Unknown,
        Implied,
        Accumulator,
        Immediate,
        ZeroPage,
        ZeroPageX,
        ZeroPageY,
        Relative,
        Absolute,
        AbsoluteX,
        AbsoluteY,
        Indirect,
        IndirectX, // ($nn,X)
        IndirectY  // ($nn),Y
    };

    struct OpCodeMeta
    {
        std::string_view Mnemonic{"???"};
        AddressMode CurrentMode{AddressMode::Unknown};
        std::uint8_t Length{1};
    };

    struct Result
    {
        std::uint16_t Address;
        std::uint8_t Length;
        std::string Text;
    };

    enum class Errors
    {
        BufferTooShort,
        UnknownOpcode
    };

    consteval auto OpcodeTableCreation()
    {
        std::array<OpCodeMeta, 256> CodeTable{};
        using enum AddressMode;

        auto ModeLength = [](AddressMode Mode) -> std::uint8_t {
            switch (Mode)
            {
            case Unknown:
            case Implied:
            case Accumulator:
                return 1;
            case Immediate:
            case ZeroPage:
            case ZeroPageX:
            case ZeroPageY:
            case Relative:
            case IndirectX:
            case IndirectY:
                return 2;
            case Absolute:
            case AbsoluteX:
            case AbsoluteY:
            case Indirect:
                return 3;
            }
            return 1;
        };

        auto Add = [&](std::uint8_t Op, std::string_view Mnem, AddressMode Mode) {
            CodeTable[Op] = {Mnem, Mode, ModeLength(Mode)};
        };

        // Load / Store
        Add(0xA9, "LDA", Immediate);
        Add(0xA5, "LDA", ZeroPage);
        Add(0xB5, "LDA", ZeroPageX);
        Add(0xAD, "LDA", Absolute);
        Add(0xBD, "LDA", AbsoluteX);
        Add(0xB9, "LDA", AbsoluteY);
        Add(0xA1, "LDA", IndirectX);
        Add(0xB1, "LDA", IndirectY);

        Add(0xA2, "LDX", Immediate);
        Add(0xA6, "LDX", ZeroPage);
        Add(0xB6, "LDX", ZeroPageY);
        Add(0xAE, "LDX", Absolute);
        Add(0xBE, "LDX", AbsoluteY);

        Add(0xA0, "LDY", Immediate);
        Add(0xA4, "LDY", ZeroPage);
        Add(0xB4, "LDY", ZeroPageX);
        Add(0xAC, "LDY", Absolute);
        Add(0xBC, "LDY", AbsoluteX);

        Add(0x85, "STA", ZeroPage);
        Add(0x95, "STA", ZeroPageX);
        Add(0x8D, "STA", Absolute);
        Add(0x9D, "STA", AbsoluteX);
        Add(0x99, "STA", AbsoluteY);
        Add(0x81, "STA", IndirectX);
        Add(0x91, "STA", IndirectY);

        Add(0x86, "STX", ZeroPage);
        Add(0x96, "STX", ZeroPageY);
        Add(0x8E, "STX", Absolute);
        Add(0x84, "STY", ZeroPage);
        Add(0x94, "STY", ZeroPageX);
        Add(0x8C, "STY", Absolute);

        // Register Transfers
        Add(0xAA, "TAX", Implied);
        Add(0xA8, "TAY", Implied);
        Add(0x8A, "TXA", Implied);
        Add(0x98, "TYA", Implied);
        Add(0xBA, "TSX", Implied);
        Add(0x9A, "TXS", Implied);

        // Stack
        Add(0x48, "PHA", Implied);
        Add(0x08, "PHP", Implied);
        Add(0x68, "PLA", Implied);
        Add(0x28, "PLP", Implied);

        // Logical
        Add(0x29, "AND", Immediate);
        Add(0x25, "AND", ZeroPage);
        Add(0x35, "AND", ZeroPageX);
        Add(0x2D, "AND", Absolute);
        Add(0x3D, "AND", AbsoluteX);
        Add(0x39, "AND", AbsoluteY);
        Add(0x21, "AND", IndirectX);
        Add(0x31, "AND", IndirectY);

        Add(0x49, "EOR", Immediate);
        Add(0x45, "EOR", ZeroPage);
        Add(0x55, "EOR", ZeroPageX);
        Add(0x4D, "EOR", Absolute);
        Add(0x5D, "EOR", AbsoluteX);
        Add(0x59, "EOR", AbsoluteY);
        Add(0x41, "EOR", IndirectX);
        Add(0x51, "EOR", IndirectY);

        Add(0x09, "ORA", Immediate);
        Add(0x05, "ORA", ZeroPage);
        Add(0x15, "ORA", ZeroPageX);
        Add(0x0D, "ORA", Absolute);
        Add(0x1D, "ORA", AbsoluteX);
        Add(0x19, "ORA", AbsoluteY);
        Add(0x01, "ORA", IndirectX);
        Add(0x11, "ORA", IndirectY);

        Add(0x24, "BIT", ZeroPage);
        Add(0x2C, "BIT", Absolute);

        // Arithmetic & Compare
        Add(0x69, "ADC", Immediate);
        Add(0x65, "ADC", ZeroPage);
        Add(0x75, "ADC", ZeroPageX);
        Add(0x6D, "ADC", Absolute);
        Add(0x7D, "ADC", AbsoluteX);
        Add(0x79, "ADC", AbsoluteY);
        Add(0x61, "ADC", IndirectX);
        Add(0x71, "ADC", IndirectY);

        Add(0xE9, "SBC", Immediate);
        Add(0xE5, "SBC", ZeroPage);
        Add(0xF5, "SBC", ZeroPageX);
        Add(0xED, "SBC", Absolute);
        Add(0xFD, "SBC", AbsoluteX);
        Add(0xF9, "SBC", AbsoluteY);
        Add(0xE1, "SBC", IndirectX);
        Add(0xF1, "SBC", IndirectY);

        Add(0xC9, "CMP", Immediate);
        Add(0xC5, "CMP", ZeroPage);
        Add(0xD5, "CMP", ZeroPageX);
        Add(0xCD, "CMP", Absolute);
        Add(0xDD, "CMP", AbsoluteX);
        Add(0xD9, "CMP", AbsoluteY);
        Add(0xC1, "CMP", IndirectX);
        Add(0xD1, "CMP", IndirectY);

        Add(0xE0, "CPX", Immediate);
        Add(0xE4, "CPX", ZeroPage);
        Add(0xEC, "CPX", Absolute);
        Add(0xC0, "CPY", Immediate);
        Add(0xC4, "CPY", ZeroPage);
        Add(0xCC, "CPY", Absolute);

        // Increments & Decrements
        Add(0xE6, "INC", ZeroPage);
        Add(0xF6, "INC", ZeroPageX);
        Add(0xEE, "INC", Absolute);
        Add(0xFE, "INC", AbsoluteX);
        Add(0xE8, "INX", Implied);
        Add(0xC8, "INY", Implied);

        Add(0xC6, "DEC", ZeroPage);
        Add(0xD6, "DEC", ZeroPageX);
        Add(0xCE, "DEC", Absolute);
        Add(0xDE, "DEC", AbsoluteX);
        Add(0xCA, "DEX", Implied);
        Add(0x88, "DEY", Implied);

        // Shifts & Rotates
        Add(0x0A, "ASL", Accumulator);
        Add(0x06, "ASL", ZeroPage);
        Add(0x16, "ASL", ZeroPageX);
        Add(0x0E, "ASL", Absolute);
        Add(0x1E, "ASL", AbsoluteX);

        Add(0x4A, "LSR", Accumulator);
        Add(0x46, "LSR", ZeroPage);
        Add(0x56, "LSR", ZeroPageX);
        Add(0x4E, "LSR", Absolute);
        Add(0x5E, "LSR", AbsoluteX);

        Add(0x2A, "ROL", Accumulator);
        Add(0x26, "ROL", ZeroPage);
        Add(0x36, "ROL", ZeroPageX);
        Add(0x2E, "ROL", Absolute);
        Add(0x3E, "ROL", AbsoluteX);

        Add(0x6A, "ROR", Accumulator);
        Add(0x66, "ROR", ZeroPage);
        Add(0x76, "ROR", ZeroPageX);
        Add(0x6E, "ROR", Absolute);
        Add(0x7E, "ROR", AbsoluteX);

        // Jumps & Calls
        Add(0x4C, "JMP", Absolute);
        Add(0x6C, "JMP", Indirect);
        Add(0x20, "JSR", Absolute);
        Add(0x60, "RTS", Implied);

        // Branches
        Add(0x90, "BCC", Relative);
        Add(0xB0, "BCS", Relative);
        Add(0xF0, "BEQ", Relative);
        Add(0x30, "BMI", Relative);
        Add(0xD0, "BNE", Relative);
        Add(0x10, "BPL", Relative);
        Add(0x50, "BVC", Relative);
        Add(0x70, "BVS", Relative);

        // Status Flag Changes
        Add(0x18, "CLC", Implied);
        Add(0xD8, "CLD", Implied);
        Add(0x58, "CLI", Implied);
        Add(0xB8, "CLV", Implied);
        Add(0x38, "SEC", Implied);
        Add(0xF8, "SED", Implied);
        Add(0x78, "SEI", Implied);

        // System Functions
        Add(0x00, "BRK", Implied);
        Add(0xEA, "NOP", Implied);
        Add(0x40, "RTI", Implied);

        return CodeTable;
    }

    inline constexpr auto OPCODE_TABLE{OpcodeTableCreation()};

    auto InstructionDisassembler(std::span<const std::uint8_t> Buffer, std::uint16_t PC)
        -> std::expected<Result, Errors>;
}

static_assert(std::ranges::count_if(OPCODE_TABLE,
                                    [](const OpCodeMeta &m) { return m.CurrentMode != AddressMode::Unknown; }) == 151,
              "NMOS 6502 must have exactly 151 official opcodes");