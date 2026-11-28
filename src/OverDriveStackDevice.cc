#include "OverDriveStackDevice.hh"

namespace openmsx {

OverDriveStackDevice::OverDriveStackDevice(const DeviceConfig& config)
	: MSXDevice(config)
	, memory(size_t(NUM_BANKS) * BANK_SIZE)
{
}

byte OverDriveStackDevice::status() const
{
	return static_cast<uint8_t>((bank & BANK_MASK) | flags[bank]);
}

byte OverDriveStackDevice::readIO(uint16_t port, EmuTime /*time*/)
{
	if ((port & 1) == 0) {
		return status();        // base+0: status
	}
	auto& sp = stackPointer[bank]; // base+1: pop
	if (sp == 0) {
		flags[bank] = FLAG_UNDERFLOW; // pop in empty stack (last operation failed)
		return 0xFF;
	}
	--sp;
	flags[bank] = 0;            // last operation succeeded
	return memory[index(sp)];
}

byte OverDriveStackDevice::peekIO(uint16_t port, EmuTime /*time*/) const
{
	// No side effects (used by the debugger): the data port shows the top of
	// the stack without popping it.
	if ((port & 1) == 0) {
		return status();
	}
	auto sp = stackPointer[bank];
	return (sp == 0) ? 0xFF : memory[index(sp - 1)];
}

void OverDriveStackDevice::writeIO(uint16_t port, byte value, EmuTime /*time*/)
{
	if ((port & 1) == 0) {
		bank = static_cast<uint8_t>(value & BANK_MASK); // select bank (flags are per bank, untouched)
		return;
	}
	auto& sp = stackPointer[bank]; // base+1: push
	if (sp >= BANK_SIZE) {
		flags[bank] = FLAG_OVERFLOW; // push in full stack: byte is discarded
		return;
	}
	memory[index(sp)] = value;
	++sp;
	flags[bank] = 0;            // last operation succeeded
}

} // namespace openmsx
