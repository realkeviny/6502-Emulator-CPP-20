module;

module disassembler;

auto InstructionDisassembler(std::span<const std::uint8_t> Buffer, std::uint16_t PC) -> std::expected<Result, Errors>
{
    if (Buffer.empty())
    {
        return std::unexpected(Errors::BufferTooShort);
    }

    const std::uint8_t Operation{Buffer[0]};
    const auto &MetaCode{OPCODE_TABLE[Operation]};

    if (MetaCode.CurrentMode == AddressMode::Unknown)
    {
        return std::unexpected(Errors::UnknownOpcode);
    }

    if (Buffer.size() < MetaCode.Length)
    {
        return std::unexpected(Errors::BufferTooShort);
    }

    auto ReadWord = [&]() -> std::uint16_t {
        return static_cast<std::uint16_t>(Buffer[1] | (static_cast<std::uint16_t>(Buffer[2]) << 8));
    };

    std::string Operand;
    switch (MetaCode.CurrentMode)
    {
    case AddressMode::Implied: {
        break;
    }
    case AddressMode::Accumulator: {
        Operand = "A";
        break;
    }
    case AddressMode::Immediate: {
        Operand = std::format("#${:02X}", Buffer[1]);
        break;
    }
    case AddressMode::ZeroPage: {
        Operand = std::format("${:02X}", Buffer[1]);
        break;
    }
    case AddressMode::ZeroPageX: {
        Operand = std::format("${:02X},X", Buffer[1]);
        break;
    }
    case AddressMode::ZeroPageY: {
        Operand = std::format("${:02X},Y", Buffer[1]);
        break;
    }
    case AddressMode::Relative: {
        const auto Offset{static_cast<std::int8_t>(Buffer[1])};
        const auto TargetAddress{static_cast<std::uint16_t>(PC + MetaCode.Length + Offset)};
        Operand = std::format("${:04X}", TargetAddress);
        break;
    }
    case AddressMode::Absolute: {
        Operand = std::format("${:04X}", ReadWord());
        break;
    }
    case AddressMode::AbsoluteX: {
        Operand = std::format("${:04X},X", ReadWord());
        break;
    }
    case AddressMode::AbsoluteY: {
        Operand = std::format("${:04X},Y", ReadWord());
        break;
    }
    case AddressMode::Indirect: {
        Operand = std::format("(${:04X})", ReadWord());
        break;
    }
    case AddressMode::IndirectX: {
        Operand = std::format("(${:02X},X)", Buffer[1]);
        break;
    }
    case AddressMode::IndirectY: {
        Operand = std::format("(${:02X}),Y", Buffer[1]);
        break;
    }
    default:
        break;
    }

    return Result{
        .Address = PC,
        .Length = MetaCode.Length,
        .Text = Operand.empty() ? std::string{MetaCode.Mnemonic} : std::format("{} {}", MetaCode.Mnemonic, Operand),
    };
}