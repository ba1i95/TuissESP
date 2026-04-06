#ifndef TUISS_ESP_H
#define TUISS_ESP_H

#include <Arduino.h>
#include <stdint.h>

#include <string>

enum class TuissModel {
  TS3000,
  TS5200,
  TS5300,
  TS2600,
  TS2900,
  TS5001,
  TS5101,
  Unknown
};

enum class TuissBatteryState {
  Unknown,
  Good,
  Low
};

struct PositionResult {
  bool valid = false;
  float openPercent = 0.0f;
};

struct BatteryResult {
  bool valid = false;
  TuissBatteryState state = TuissBatteryState::Unknown;
};

struct ModelCapabilities {
  TuissModel model = TuissModel::Unknown;
  const char* modelName = "Unknown";
  bool supportsOpenCloseStop = false;
  bool supportsSetOpenPercent = false;
  bool supportsGetPosition = false;
  bool supportsBatteryState = false;
  bool supportsSpeedControl = false;
  bool supportsLimits = false;
  bool verifiedByTuissESP = false;
  bool documentedByTuiss2HA = false;
};

class TuissESPTransport;

class TuissESP {
public:
  TuissESP(TuissModel model, const char* blindIdMac);
  ~TuissESP();

  bool begin();

  bool open();
  bool close();
  bool stop();
  bool setOpenPercent(uint8_t percentOpen);

  bool getPosition(PositionResult& out);
  bool getBattery(BatteryResult& out);

  bool setSpeedStandard();
  bool setSpeedComfort();
  bool setSpeedSlow();

  bool limitsInitialise();
  bool limitsMoveUp();
  bool limitsMoveDown();
  bool limitsStepUp();
  bool limitsStepDown();
  bool limitsStop();
  bool limitsSet();

  const ModelCapabilities& capabilities() const;
  bool lastPosition(PositionResult& out) const;
  bool lastBattery(BatteryResult& out) const;

  TuissESP(const TuissESP&) = delete;
  TuissESP& operator=(const TuissESP&) = delete;

private:
  bool ready() const;
  bool runCommandNoResponse(const std::string& commandHex);
  bool runCommandForPosition(const std::string& commandHex, PositionResult& out);
  bool runCommandForBattery(const std::string& commandHex, BatteryResult& out);

  TuissModel model_;
  ModelCapabilities capabilities_;
  uint8_t blindIdBytes_[6];
  bool blindIdValid_;
  bool begun_;
  PositionResult lastPosition_;
  BatteryResult lastBattery_;
  TuissESPTransport* transport_;
};

#endif
