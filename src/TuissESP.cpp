#include "TuissESP.h"

#include <NimBLEDevice.h>

#include "TuissESPProtocol.h"
#include "TuissESPTransport.h"

namespace {

bool gNimbleInitialised = false;

}  // namespace

TuissESP::TuissESP(TuissModel model, const char* blindIdMac)
    : model_(model),
      capabilities_(TuissESPProtocol::capabilitiesForModel(model)),
      blindIdValid_(TuissESPProtocol::parseBlindIdMac(blindIdMac, blindIdBytes_)),
      begun_(false),
      transport_(nullptr) {
}

TuissESP::~TuissESP() {
  delete transport_;
  transport_ = nullptr;
}

bool TuissESP::begin() {
  if (begun_) {
    return true;
  }

  if (!blindIdValid_) {
    return false;
  }

  if (!gNimbleInitialised) {
    NimBLEDevice::init("");
    NimBLEDevice::setPower(ESP_PWR_LVL_P9);
    gNimbleInitialised = true;
  }

  if (!transport_) {
    transport_ = new TuissESPTransport();
    if (!transport_) {
      return false;
    }
  }

  begun_ = true;
  return true;
}

bool TuissESP::open() {
  if (!capabilities_.supportsOpenCloseStop) {
    return false;
  }
  return setOpenPercent(100);
}

bool TuissESP::close() {
  if (!capabilities_.supportsOpenCloseStop) {
    return false;
  }
  return setOpenPercent(0);
}

bool TuissESP::stop() {
  if (!ready() || !capabilities_.supportsOpenCloseStop) {
    return false;
  }
  return runCommandNoResponse(TuissESPProtocol::buildStopCommand());
}

bool TuissESP::setOpenPercent(uint8_t percentOpen) {
  if (!ready() || !capabilities_.supportsSetOpenPercent) {
    return false;
  }
  return runCommandNoResponse(TuissESPProtocol::buildSetOpenPercentCommand(percentOpen));
}

bool TuissESP::getPosition(PositionResult& out) {
  out = PositionResult();
  if (!ready() || !capabilities_.supportsGetPosition) {
    return false;
  }
  return runCommandForPosition(TuissESPProtocol::buildGetPositionCommand(), out);
}

bool TuissESP::getBattery(BatteryResult& out) {
  out = BatteryResult();
  if (!ready() || !capabilities_.supportsBatteryState) {
    return false;
  }
  return runCommandForBattery(TuissESPProtocol::buildGetBatteryCommand(), out);
}

bool TuissESP::setSpeedStandard() {
  if (!ready() || !capabilities_.supportsSpeedControl) {
    return false;
  }
  return runCommandNoResponse(TuissESPProtocol::buildSpeedStandardCommand());
}

bool TuissESP::setSpeedComfort() {
  if (!ready() || !capabilities_.supportsSpeedControl) {
    return false;
  }
  return runCommandNoResponse(TuissESPProtocol::buildSpeedComfortCommand());
}

bool TuissESP::setSpeedSlow() {
  if (!ready() || !capabilities_.supportsSpeedControl) {
    return false;
  }
  return runCommandNoResponse(TuissESPProtocol::buildSpeedSlowCommand());
}

bool TuissESP::limitsInitialise() {
  if (!ready() || !capabilities_.supportsLimits) {
    return false;
  }

  PositionResult ignore;
  const bool positionOk = runCommandForPosition(TuissESPProtocol::buildGetPositionCommand(), ignore);
  delay(250);
  const bool initOk = runCommandNoResponse(TuissESPProtocol::buildLimitsInitialiseCommand());
  return positionOk && initOk;
}

bool TuissESP::limitsMoveUp() {
  if (!ready() || !capabilities_.supportsLimits) {
    return false;
  }
  return runCommandNoResponse(TuissESPProtocol::buildLimitsMoveUpCommand());
}

bool TuissESP::limitsMoveDown() {
  if (!ready() || !capabilities_.supportsLimits) {
    return false;
  }
  return runCommandNoResponse(TuissESPProtocol::buildLimitsMoveDownCommand());
}

bool TuissESP::limitsStepUp() {
  if (!ready() || !capabilities_.supportsLimits) {
    return false;
  }
  return runCommandNoResponse(TuissESPProtocol::buildLimitsStepUpCommand());
}

bool TuissESP::limitsStepDown() {
  if (!ready() || !capabilities_.supportsLimits) {
    return false;
  }
  return runCommandNoResponse(TuissESPProtocol::buildLimitsStepDownCommand());
}

bool TuissESP::limitsStop() {
  if (!ready() || !capabilities_.supportsLimits) {
    return false;
  }
  return runCommandNoResponse(TuissESPProtocol::buildStopCommand());
}

bool TuissESP::limitsSet() {
  if (!ready() || !capabilities_.supportsLimits) {
    return false;
  }
  return runCommandNoResponse(TuissESPProtocol::buildLimitsSetCommand());
}

const ModelCapabilities& TuissESP::capabilities() const {
  return capabilities_;
}

bool TuissESP::lastPosition(PositionResult& out) const {
  if (!lastPosition_.valid) {
    return false;
  }
  out = lastPosition_;
  return true;
}

bool TuissESP::lastBattery(BatteryResult& out) const {
  if (!lastBattery_.valid) {
    return false;
  }
  out = lastBattery_;
  return true;
}

bool TuissESP::ready() const {
  return begun_ && blindIdValid_ && transport_;
}

bool TuissESP::runCommandNoResponse(const std::string& commandHex) {
  TuissESPTransport::SessionResult result;
  return transport_->runCommand(
      model_, blindIdBytes_, commandHex, TuissESPTransport::DecodeTarget::None, result);
}

bool TuissESP::runCommandForPosition(const std::string& commandHex, PositionResult& out) {
  TuissESPTransport::SessionResult result;
  if (!transport_->runCommand(
          model_, blindIdBytes_, commandHex, TuissESPTransport::DecodeTarget::Position, result)) {
    return false;
  }

  if (!result.position.valid) {
    return false;
  }

  lastPosition_ = result.position;
  out = result.position;
  return true;
}

bool TuissESP::runCommandForBattery(const std::string& commandHex, BatteryResult& out) {
  TuissESPTransport::SessionResult result;
  if (!transport_->runCommand(
          model_, blindIdBytes_, commandHex, TuissESPTransport::DecodeTarget::Battery, result)) {
    return false;
  }

  if (!result.battery.valid) {
    return false;
  }

  lastBattery_ = result.battery;
  out = result.battery;
  return true;
}
