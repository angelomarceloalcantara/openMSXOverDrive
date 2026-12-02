#ifndef OVERDRIVEDEVICE_HH
#define OVERDRIVEDEVICE_HH

#include "EnumSetting.hh"
#include "IntegerSetting.hh"
#include "MSXDevice.hh"
#include "Socket.hh"
#include "StringSetting.hh"

#include <chrono>
#include <cstdint>
#include <string>

namespace openmsx {

/** OverDrive: an I/O device that forwards every IN/OUT on its 4 ports to an
  * external "virtual device" server (e.g. a Python script) over TCP or UDP.
  *
  * Ports (relative to the base port given in the XML <io> element):
  *   base+0  device
  *   base+1  subdevice
  *   base+2  data
  *   base+3  command
  *
  * Wire format, always 3 bytes, every field is an unsigned byte (uint8):
  *   [0] I/O port
  *   [1] operation: OP_READ (0x52) or OP_WRITE (0x57)
  *   [2] value
  *   OUT: port, OP_WRITE, byte written  -> the server replies with 1 byte: REPLY_ACK
  *   IN : port, OP_READ,  0x00          -> the server replies with 1 byte: the data
  *
  * Handshake (stop-and-wait): EVERY frame gets exactly one reply byte, and the
  * next frame is only sent after that reply arrived. So the server decides the
  * pace: it answers only when it has finished processing the frame.
  * Python side: data[1] is an int, compare with 0x52 / 0x57 (or ord('R') / ord('W')).
  */
class OverDriveDevice final : public MSXDevice
{
public:
	enum class Protocol : uint8_t { TCP, UDP };

	// Operation codes of the wire format (second byte of a frame).
	static constexpr uint8_t OP_READ  = 0x52; // 'R'
	static constexpr uint8_t OP_WRITE = 0x57; // 'W'

	// Reply of the server to a write frame (0x06 = ASCII ACK).
	static constexpr uint8_t REPLY_ACK = 0x06;

	explicit OverDriveDevice(const DeviceConfig& config);
	~OverDriveDevice() override;

	byte readIO(uint16_t port, EmuTime time) override;
	byte peekIO(uint16_t port, EmuTime time) const override;
	void writeIO(uint16_t port, byte value, EmuTime time) override;

private:
	using Clock = std::chrono::steady_clock;

	struct Endpoint {
		Protocol protocol = Protocol::TCP;
		std::string host;
		int port = 0;
		bool operator==(const Endpoint&) const = default;
	};

	[[nodiscard]] Endpoint currentEndpoint() const;
	[[nodiscard]] bool ensureConnected();
	void disconnect();
	void fail(const char* reason);
	[[nodiscard]] bool sendFrame(uint8_t port, uint8_t op, uint8_t value);
	[[nodiscard]] bool recvByte(byte& result);
	void drainDatagrams();

private:
	SocketActivator socketActivator; // initializes winsock on Windows
	EnumSetting<Protocol> protocolSetting;
	StringSetting hostSetting;
	IntegerSetting portSetting;
	IntegerSetting timeoutSetting;

	SOCKET sock = OPENMSX_INVALID_SOCKET;
	Endpoint connected; // endpoint 'sock' is connected to
	Clock::time_point retryAt{}; // after a failure: no network I/O before this moment
	bool warned = false; // already warned about the current failure?
};

} // namespace openmsx

#endif
