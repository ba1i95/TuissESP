#ifndef TUISS_ESP_TRANSPORT_H
#define TUISS_ESP_TRANSPORT_H

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <stddef.h>
#include <stdint.h>

#include <string>

#include "TuissESP.h"

class TuissESPTransportScanCallbacks;

class TuissESPTransport {
public:
  enum class DecodeTarget {
    None,
    Position,
    Battery
  };

  struct SessionResult {
    bool commandSent = false;
    bool responseValid = false;
    PositionResult position;
    BatteryResult battery;
  };

  TuissESPTransport();
  ~TuissESPTransport();

  bool runCommand(TuissModel model,
                  const uint8_t blindId[6],
                  const std::string& commandHex,
                  DecodeTarget decodeTarget,
                  SessionResult& out);

private:
  static constexpr size_t kNotifyFrameCount = 5;
  static constexpr size_t kNotifyFrameMaxLength = 96;

  struct NotifyFrame {
    bool valid = false;
    size_t length = 0;
    uint32_t timestampMs = 0;
    uint8_t data[kNotifyFrameMaxLength] = {0};
  };

  bool scanForTarget();
  void handleScanResult(const NimBLEAdvertisedDevice& adv);
  bool runSession(const NimBLEAdvertisedDevice& adv,
                  const std::string& commandHex,
                  DecodeTarget decodeTarget,
                  SessionResult& out);

  bool connectWithRetryNoMtu(NimBLEClient* client, const NimBLEAdvertisedDevice& adv);
  bool findWriteNotify(NimBLEClient* client,
                       NimBLERemoteCharacteristic*& outWrite,
                       NimBLERemoteCharacteristic*& outNotify);

  void clearNotifyFrames();
  void pushNotifyFrame(const uint8_t* data, size_t len);
  bool waitForAnyNotify(uint32_t timeoutMs, uint32_t startingSequence);
  bool waitForDesiredFrame(DecodeTarget decodeTarget, SessionResult& out);
  bool decodeNewestPosition(PositionResult& out) const;
  bool decodeNewestBattery(BatteryResult& out) const;

  static void onNotifyCB(NimBLERemoteCharacteristic* characteristic,
                         uint8_t* data,
                         size_t len,
                         bool isNotify);

  static TuissESPTransport* activeTransport_;

  TuissESPTransportScanCallbacks* scanCallbacks_;
  volatile bool found_;
  NimBLEAdvertisedDevice* foundAdv_;
  volatile uint32_t notifySequence_;
  NotifyFrame notifyFrames_[kNotifyFrameCount];
  size_t notifyFrameWriteIndex_;
  size_t notifyFrameCount_;

  TuissModel currentModel_;
  uint8_t currentBlindId_[6];

  friend class TuissESPTransportScanCallbacks;
};

#endif
