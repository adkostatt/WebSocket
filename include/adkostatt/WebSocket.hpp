#pragma once
#include <adkostatt/Endianness.hpp>
#include <adkostatt/HttpWrapper.hpp>

namespace adkostatt {
namespace WebSocket {
// Client must open handshake
inline char *GenerateClientHandshake(char *buffer, const int size,
                                     const char *uri, const int uriSize,
                                     const char *host, const int hostSize) {
  Http::Generator generator(buffer, size);
  generator.GenerateRequest(
      {uri, uriSize, Http::MethodType::Get, Http::HttpVersion::v1});
  generator.GenerateHeader({"Host", host, 4, hostSize});
  generator.GenerateHeader({"Upgrade", "websocket", 7, 9});
  generator.GenerateHeader({"Connection", "Upgrade", 10, 7});
  generator.GenerateHeader(
      {"Sec-WebSocket-Key", "AQIDBAUGBwgJCgsMDQ4PEC==", 17, 24});
  generator.GenerateHeader({"Sec-WebSocket-Version", "13", 21, 2});
  return generator.Finalise();
}
// buffer must be at least 14 bytes long
inline char *GenerateClientFrame(char *buffer,
                                 const Endianness::BE<uint64_t> frameSize) {
  static constexpr Endianness::BE<uint16_t> PAYLOAD_LEN{0b1000001011111111};
  *reinterpret_cast<uint16_t *>(buffer) = PAYLOAD_LEN;
  *reinterpret_cast<uint64_t *>(buffer + 2) = frameSize;
  *reinterpret_cast<uint32_t *>(buffer + 10) =
      0; // Nulled mask key, so XOR is noop
  return buffer + 14;
}
// in worst way buffer must be at least 14 bytes long
inline const char *ParseClientFrame(const char *buffer, uint64_t *frameSize,
                                    uint32_t *maskKey) {
  uint8_t size = buffer[1];
  if (size == 254) {
    *frameSize = *reinterpret_cast<const uint16_t *>(buffer + 2);
    buffer += 4;
  } else if (size == 255) {
    *frameSize = *reinterpret_cast<const uint64_t *>(buffer + 2);
    buffer += 10;
  } else [[likely]] {
    *frameSize = size;
    buffer += 2;
  }
  *maskKey = *reinterpret_cast<const uint32_t *>(buffer);
  return buffer + 4;
}
// buffer size must be multiple of 8 bytes and buffer must point to payload data
// start and buffer must contain full payload data
inline void UnmaskClientFrame(uint64_t *buffer, uint64_t *frameEnd,
                              const uint32_t maskKey) {
  const uint64_t maskKey64 = (static_cast<uint64_t>(maskKey) << 32) | maskKey;
  while (buffer < frameEnd) {
    *buffer ^= maskKey64;
    ++buffer;
  }
}
inline char *GenerateServerHandshake(char *buffer, const uint64_t size) {
  Http::Generator generator(buffer, size);
  generator.GenerateResponse(
      {Http::StatusCode::SwitchingProtocols, Http::HttpVersion::v1});
  generator.GenerateHeader({"Upgrade", "websocket", 7, 9});
  generator.GenerateHeader({"Connection", "Upgrade", 10, 7});
  generator.GenerateHeader({"Sec-WebSocket-Version", "13", 21, 2});
  generator.GenerateHeader(
      {"Sec-WebSocket-Accept", "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=", 20,
       28}); // TODO: Later check is other clients ignore this
  return generator.Finalise();
}
// buffer must be at least 10 bytes long
inline char *GenerateServerFrame(char *buffer,
                                 const Endianness::BE<uint64_t> frameSize) {
  static constexpr Endianness::BE<uint16_t> PAYLOAD_LEN{0b1000001001111111};
  *reinterpret_cast<uint16_t *>(buffer) = PAYLOAD_LEN;
  *reinterpret_cast<uint64_t *>(buffer + 2) = frameSize;
  return buffer + 10;
}
// in worst way buffer must be at least 10 bytes long
inline const char *ParseServerFrame(const char *buffer, uint64_t *frameSize) {
  uint8_t size = buffer[1];
  if (size == 126) {
    *frameSize = *reinterpret_cast<const uint16_t *>(buffer + 2);
    return buffer + 4;
  } else if (size == 127) {
    *frameSize = *reinterpret_cast<const uint64_t *>(buffer + 2);
    return buffer + 10;
  } else [[likely]] {
    *frameSize = size; // Check it. Change to Endianness::HostToBe if needed
    return buffer + 2;
  }
}
} // namespace WebSocket
} // namespace adkostatt
