#ifndef TUISS_ESP_PROTOCOL_H
#define TUISS_ESP_PROTOCOL_H

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

#include "TuissESP.h"

namespace TuissESPProtocol {

const NimBLEUUID& writeUuid();
const NimBLEUUID& notifyUuid();

const uint8_t* keepaliveBytes();
size_t keepaliveLength();

const ModelCapabilities& capabilitiesForModel(TuissModel model);
const char* modelNameFor(TuissModel model);

bool parseBlindIdMac(const char* blindIdMac, uint8_t out[6]);
bool blindIdContainedInManufacturerData(const uint8_t* manufacturerData,
                                        size_t manufacturerLength,
                                        const uint8_t blindId[6]);

void printHex(Stream& stream, const uint8_t* data, size_t len);
std::vector<uint8_t> hexToBytes(const std::string& hex);

std::string buildStopCommand();
std::string buildGetPositionCommand();
std::string buildGetBatteryCommand();

std::string buildSpeedSlowCommand();
std::string buildSpeedComfortCommand();
std::string buildSpeedStandardCommand();

std::string buildLimitsMoveUpCommand();
std::string buildLimitsMoveDownCommand();
std::string buildLimitsStepUpCommand();
std::string buildLimitsStepDownCommand();
std::string buildLimitsInitialiseCommand();
std::string buildLimitsSetCommand();

std::string buildTimestampCommand();
std::string buildSetOpenPercentCommand(uint8_t percentOpen);

bool decodePositionFromFrame(const uint8_t* data, size_t len, PositionResult& out);
bool decodeBatteryFromFrame(const uint8_t* data, size_t len, BatteryResult& out);

}  // namespace TuissESPProtocol

#endif
