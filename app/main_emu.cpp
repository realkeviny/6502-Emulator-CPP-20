import cpu;
import disassembler;
import std;

int main(int argc, char const *argv[])
{
    // MOS6502::Memory bar1;
    // MOS6502::CPU MyCPU;
    // MyCPU.Reset(bar1);
    // bar1[0xFFFC] = MOS6502::CPU::INST_JSR;
    // bar1[0xFFFD] = 0x22;
    // bar1[0xFFFE] = 0x33;
    // bar1[0x3322] = MOS6502::CPU::INST_LDA_IMM;
    // bar1[0x3323] = 0x17;

    // MyCPU.Execute(8, bar1);
    std::array<std::uint8_t, 5> Code{0xA9, 0x42, 0xAA, 0xD0, 0xFB};
    std::size_t Offset = 0;
    std::uint16_t PC = 0xFF00;

    while (Offset < Code.size())
    {
        auto Res = InstructionDisassembler(std::span{Code}.subspan(Offset), PC);
        if (!Res)
            break;
        std::println("{:04X}: {}", Res->Address, Res->Text);
        Offset += Res->Length;
        PC += Res->Length;
    }
    return 0;
}