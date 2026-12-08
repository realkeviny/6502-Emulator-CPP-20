module;

module cpu;

import std;

namespace MOS6502
{
void Memory::init()
{
    std::ranges::fill(Data, 0);
}
} // namespace MOS6502