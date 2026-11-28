#ifndef OVERDRIVESTACKDEVICE_HH
#define OVERDRIVESTACKDEVICE_HH

#include "MSXDevice.hh"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace openmsx {

/** OverDriveStack: stack memory mapped in I/O.
  * 16 banks x 64 KB = 1024 KB. Every bank is an independent stack with its
  * own stack pointer.
  *
  * Ports (the base port given in the XML <io> element must be even):
  *   base+0  Select Bank Port
  *             write: select bank (bits 3-0, the other bits are ignored)
  *             read : status
  *   base+1  Data Port
  *             write: push
  *             read : pop
  *
  * Status byte:   x x o u b b b b
  *                    | | +-----+--> selected bank (0..15)
  *                    | +----------> 1: underflow (pop in empty stack)
  *                    +-------------> 1: overflow  (push in full stack)
  *
  * The overflow/underflow flags belong to each bank and always reflect the
  * LAST push/pop done on that bank: a failed operation sets its flag, a
  * successful one clears both. Selecting another bank and reading the status
  * port never change them, so the status of a stack can be checked when its
  * bank is selected again.
  */
class OverDriveStackDevice final : public MSXDevice
{
public:
	static constexpr unsigned NUM_BANKS = 16;
	static constexpr unsigned BANK_SIZE = 64 * 1024;

	static constexpr uint8_t BANK_MASK      = 0x0F;
	static constexpr uint8_t FLAG_UNDERFLOW = 0x10; // bit 4
	static constexpr uint8_t FLAG_OVERFLOW  = 0x20; // bit 5

	explicit OverDriveStackDevice(const DeviceConfig& config);

	byte readIO(uint16_t port, EmuTime time) override;
	byte peekIO(uint16_t port, EmuTime time) const override;
	void writeIO(uint16_t port, byte value, EmuTime time) override;

private:
	[[nodiscard]] byte status() const;
	[[nodiscard]] size_t index(uint32_t sp) const {
		return size_t(bank) * BANK_SIZE + sp;
	}

private:
	std::vector<uint8_t> memory;                 // NUM_BANKS * BANK_SIZE bytes
	std::array<uint32_t, NUM_BANKS> stackPointer{}; // 0 = empty, BANK_SIZE = full
	uint8_t bank = 0;
	std::array<uint8_t, NUM_BANKS> flags{}; // result of the last push/pop, per bank
};

} // namespace openmsx

#endif
