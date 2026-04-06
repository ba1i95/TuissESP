#include "TuissESPProtocol.h"

#include <ctype.h>
#include <cstring>
#include <stdlib.h>

namespace TuissESPProtocol {

namespace {

static const NimBLEUUID kWriteUuid("00010405-0405-0607-0809-0a0b0c0d1910");
static const NimBLEUUID kNotifyUuid("00010304-0405-0607-0809-0a0b0c0d1910");

static const uint8_t kKeepalive[] = {
  0xFF, 0x03, 0x03, 0x03, 0x03, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78
};

static const ModelCapabilities kCapabilities[] = {
  {TuissModel::TS3000, "TS3000", true, true, true, true, false, true, false, true},
  {TuissModel::TS5200, "TS5200", true, true, true, true, true, true, false, true},
  {TuissModel::TS5300, "TS5300", true, true, true, true, false, true, false, true},
  {TuissModel::TS2600, "TS2600", true, true, true, true, false, true, false, true},
  {TuissModel::TS2900, "TS2900", true, true, true, true, false, true, false, true},
  {TuissModel::TS5001, "TS5001", true, true, true, true, true, true, true, true},
  {TuissModel::TS5101, "TS5101", true, true, true, true, true, true, false, true},
  {TuissModel::Unknown, "Unknown", false, false, false, false, false, false, false, false}
};

uint8_t hexNibble(char c) {
  if (c >= '0' && c <= '9') return static_cast<uint8_t>(c - '0');
  if (c >= 'a' && c <= 'f') return static_cast<uint8_t>(c - 'a' + 10);
  if (c >= 'A' && c <= 'F') return static_cast<uint8_t>(c - 'A' + 10);
  return 0;
}

std::string hexByte(uint8_t value) {
  static const char* kHex = "0123456789abcdef";
  std::string out;
  out.reserve(2);
  out.push_back(kHex[(value >> 4) & 0x0F]);
  out.push_back(kHex[value & 0x0F]);
  return out;
}

int monthFromStr(const char* month) {
  if (!strncmp(month, "Jan", 3)) return 1;
  if (!strncmp(month, "Feb", 3)) return 2;
  if (!strncmp(month, "Mar", 3)) return 3;
  if (!strncmp(month, "Apr", 3)) return 4;
  if (!strncmp(month, "May", 3)) return 5;
  if (!strncmp(month, "Jun", 3)) return 6;
  if (!strncmp(month, "Jul", 3)) return 7;
  if (!strncmp(month, "Aug", 3)) return 8;
  if (!strncmp(month, "Sep", 3)) return 9;
  if (!strncmp(month, "Oct", 3)) return 10;
  if (!strncmp(month, "Nov", 3)) return 11;
  if (!strncmp(month, "Dec", 3)) return 12;
  return 1;
}

float clampPercent(float value) {
  if (value < 0.0f) return 0.0f;
  if (value > 100.0f) return 100.0f;
  return value;
}

}  // namespace

const NimBLEUUID& writeUuid() {
  return kWriteUuid;
}

const NimBLEUUID& notifyUuid() {
  return kNotifyUuid;
}

const uint8_t* keepaliveBytes() {
  return kKeepalive;
}

size_t keepaliveLength() {
  return sizeof(kKeepalive);
}

const ModelCapabilities& capabilitiesForModel(TuissModel model) {
  for (size_t i = 0; i < (sizeof(kCapabilities) / sizeof(kCapabilities[0])); ++i) {
    if (kCapabilities[i].model == model) {
      return kCapabilities[i];
    }
  }
  return kCapabilities[(sizeof(kCapabilities) / sizeof(kCapabilities[0])) - 1];
}

const char* modelNameFor(TuissModel model) {
  return capabilitiesForModel(model).modelName;
}

bool parseBlindIdMac(const char* blindIdMac, uint8_t out[6]) {
  if (!blindIdMac || !out) {
    return false;
  }

  size_t written = 0;
  const char* cursor = blindIdMac;

  while (*cursor && written < 6) {
    if (!isxdigit(static_cast<unsigned char>(cursor[0])) ||
        !isxdigit(static_cast<unsigned char>(cursor[1]))) {
      return false;
    }

    out[written] = static_cast<uint8_t>((hexNibble(cursor[0]) << 4) | hexNibble(cursor[1]));
    ++written;
    cursor += 2;

    if (written == 6) {
      break;
    }

    if (*cursor != ':' && *cursor != '-') {
      return false;
    }
    ++cursor;
  }

  return written == 6 && *cursor == '\0';
}

bool blindIdContainedInManufacturerData(const uint8_t* manufacturerData,
                                        size_t manufacturerLength,
                                        const uint8_t blindId[6]) {
  if (!manufacturerData || !blindId || manufacturerLength < 6) {
    return false;
  }

  for (size_t i = 0; i <= (manufacturerLength - 6); ++i) {
    bool matches = true;
    for (size_t j = 0; j < 6; ++j) {
      if (manufacturerData[i + j] != blindId[j]) {
        matches = false;
        break;
      }
    }
    if (matches) {
      return true;
    }
  }

  return false;
}

void printHex(Stream& stream, const uint8_t* data, size_t len) {
  if (!data) {
    return;
  }

  for (size_t i = 0; i < len; ++i) {
    if (data[i] < 16) {
      stream.print('0');
    }
    stream.print(data[i], HEX);
  }
}

std::vector<uint8_t> hexToBytes(const std::string& hex) {
  std::vector<uint8_t> out;
  out.reserve(hex.size() / 2);

  // This helper is used with internal command strings that are expected
  // to already be valid hexadecimal.
  for (size_t i = 0; (i + 1) < hex.size(); i += 2) {
    out.push_back(static_cast<uint8_t>((hexNibble(hex[i]) << 4) | hexNibble(hex[i + 1])));
  }

  return out;
}

std::string buildStopCommand() {
  return "ff78ea415f0301";
}

std::string buildGetPositionCommand() {
  return "ff78ea41d10301";
}

std::string buildGetBatteryCommand() {
  return "ff78ea41f00301";
}

std::string buildSpeedSlowCommand() {
  return "ff78ea41f200";
}

std::string buildSpeedComfortCommand() {
  return "ff78ea41f201";
}

std::string buildSpeedStandardCommand() {
  return "ff78ea41f202";
}

std::string buildLimitsMoveUpCommand() {
  return "ff78ea41cf0301";
}

std::string buildLimitsMoveDownCommand() {
  return "ff78ea411f0301";
}

std::string buildLimitsStepUpCommand() {
  return "ff78ea41220301";
}

std::string buildLimitsStepDownCommand() {
  return "ff78ea41230301";
}

std::string buildLimitsInitialiseCommand() {
  return "ff78ea41210301";
}

std::string buildLimitsSetCommand() {
  return "ff78ea41410301";
}

std::string buildTimestampCommand() {
  const char* date = __DATE__;
  const char* time = __TIME__;

  const int month = monthFromStr(date);
  const int day = atoi(date + 4);
  const int year = atoi(date + 7);
  const int hour = atoi(time);
  const int minute = atoi(time + 3);
  const int second = atoi(time + 6);

  int shortYear = year - 2000;
  if (shortYear < 0) shortYear = 0;
  if (shortYear > 255) shortYear = 255;

  std::string command = "ff78ea410200";
  command += hexByte(static_cast<uint8_t>(shortYear));
  command += hexByte(static_cast<uint8_t>(month));
  command += hexByte(static_cast<uint8_t>(day));
  command += hexByte(static_cast<uint8_t>(hour));
  command += hexByte(static_cast<uint8_t>(minute));
  command += hexByte(static_cast<uint8_t>(second));
  return command;
}

std::string buildSetOpenPercentCommand(uint8_t percentOpen) {
  if (percentOpen > 100) {
    percentOpen = 100;
  }

  // TS5001 position commands use the public open percentage for the
  // position byte, while the group byte follows an inverse band mapping.
  const uint8_t protocolPositionPercentOpen = percentOpen;
  const uint8_t protocolGroupBandPercent = static_cast<uint8_t>(100 - percentOpen);
  const uint16_t raw =
      static_cast<uint16_t>((static_cast<uint16_t>(protocolPositionPercentOpen) * 10) % 256);
  const uint8_t positionValue = static_cast<uint8_t>(raw);

  uint8_t group = 0x03;
  if (protocolGroupBandPercent > 74) {
    group = 0x00;
  } else if (protocolGroupBandPercent > 48) {
    group = 0x01;
  } else if (protocolGroupBandPercent > 23) {
    group = 0x02;
  }

  std::string command = "ff78ea41bf03";
  command += hexByte(positionValue);
  command += hexByte(group);
  return command;
}

bool decodePositionFromFrame(const uint8_t* data, size_t len, PositionResult& out) {
  out = PositionResult();

  if (!data || len < 9) {
    return false;
  }

  // Current TS5001 captures consistently place the user-facing open
  // percentage in bytes 7-8 as a 0.1% fixed-point value. This decode is
  // intentionally permissive; a stronger frame discriminator can be added
  // later if future captures establish one reliably.
  const uint16_t raw =
      static_cast<uint16_t>(data[7]) | (static_cast<uint16_t>(data[8]) << 8);
  const float openPercent = raw / 10.0f;

  out.valid = true;
  out.openPercent = clampPercent(openPercent);
  return true;
}

bool decodeBatteryFromFrame(const uint8_t* data, size_t len, BatteryResult& out) {
  out = BatteryResult();

  if (!data || len < 6) {
    return false;
  }

  if (data[4] != 0xD2) {
    return false;
  }

  out.valid = true;
  out.state = (len == 7 || data[5] >= 10) ? TuissBatteryState::Low : TuissBatteryState::Good;
  return true;
}

}  // namespace TuissESPProtocol
