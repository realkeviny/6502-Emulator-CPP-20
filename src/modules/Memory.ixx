module;

export module cpu:memory;

import std;
import :types;

export namespace MOS6502
{
struct Memory
{
    static constexpr std::uint32_t MAX_SIZE{1024 * 64};
    std::array<Byte, MAX_SIZE> Data{};

    void init();

    // Read 1 Byte
    Byte operator[](std::uint32_t Address) const
    {
        // Assume the address is less than MAX_SIZE
        return Data[Address];
    }

    // Write 1 Byte
    Byte &operator[](std::uint32_t Address)
    {
        // Assume the address is less than MAX_SIZE
        return Data[Address];
    }

    // Consecutive Loading
    void LoadCode(Word Address, std::span<Byte> Code)
    {
        // e.g. 10B at 0x0200 [0x0200, 0x0209]:
        // 0x0200 + 10 Bytes = 0x020A <= 0x10000
        if (Address + Code.size() <= Data.size())
        {
            std::ranges::copy(Code, Data.begin() + Address);
        }
    }
};
} // namespace MOS6502