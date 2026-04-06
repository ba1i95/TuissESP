#include "TuissESPTransport.h"

#include <cstring>
#include <vector>

#include "TuissESPProtocol.h"

namespace {

static const uint32_t kScanTimeoutMs = 60000;
static const uint32_t kConnectTimeoutMs = 6000;
static const uint32_t kFrameWaitTotalMs = 3500;
static const uint32_t kFrameWaitSliceMs = 450;
static const bool kPrintGattDump = false;

void dumpGattTree(NimBLEClient* client) {
  Serial.println("----- GATT DUMP START -----");
  const auto services = client->getServices(true);
  Serial.printf("Services discovered: %u\n", static_cast<unsigned>(services.size()));

  for (auto* service : services) {
    if (!service) {
      continue;
    }

    Serial.print("SVC  ");
    Serial.println(service->getUUID().toString().c_str());

    const auto characteristics = service->getCharacteristics(true);
    Serial.printf("  Chars: %u\n", static_cast<unsigned>(characteristics.size()));

    for (auto* characteristic : characteristics) {
      if (!characteristic) {
        continue;
      }

      Serial.print("  CHR  ");
      Serial.print(characteristic->getUUID().toString().c_str());
      Serial.print("  props=");
      if (characteristic->canRead()) Serial.print("R");
      if (characteristic->canWrite()) Serial.print("W");
      if (characteristic->canWriteNoResponse()) Serial.print("w");
      if (characteristic->canNotify()) Serial.print("N");
      if (characteristic->canIndicate()) Serial.print("I");
      Serial.println();
    }
  }

  Serial.println("----- GATT DUMP END -----");
}

}  // namespace

class TuissESPTransportScanCallbacks : public NimBLEScanCallbacks {
public:
  explicit TuissESPTransportScanCallbacks(TuissESPTransport* owner) : owner_(owner) {}

  void onResult(const NimBLEAdvertisedDevice* adv) override {
    if (owner_ && adv) {
      owner_->handleScanResult(*adv);
    }
  }

private:
  TuissESPTransport* owner_;
};

TuissESPTransport* TuissESPTransport::activeTransport_ = nullptr;

TuissESPTransport::TuissESPTransport()
    : scanCallbacks_(new TuissESPTransportScanCallbacks(this)),
      found_(false),
      foundAdv_(nullptr),
      notifySequence_(0),
      notifyFrameWriteIndex_(0),
      notifyFrameCount_(0),
      currentModel_(TuissModel::Unknown) {
  memset(currentBlindId_, 0, sizeof(currentBlindId_));
}

TuissESPTransport::~TuissESPTransport() {
  if (foundAdv_) {
    delete foundAdv_;
    foundAdv_ = nullptr;
  }

  delete scanCallbacks_;
  scanCallbacks_ = nullptr;
}

bool TuissESPTransport::runCommand(TuissModel model,
                                   const uint8_t blindId[6],
                                   const std::string& commandHex,
                                   DecodeTarget decodeTarget,
                                   SessionResult& out) {
  out = SessionResult();
  currentModel_ = model;
  memcpy(currentBlindId_, blindId, sizeof(currentBlindId_));

  if (foundAdv_) {
    delete foundAdv_;
    foundAdv_ = nullptr;
  }

  found_ = false;
  clearNotifyFrames();

  if (!scanForTarget()) {
    return false;
  }

  const bool ok = foundAdv_ && runSession(*foundAdv_, commandHex, decodeTarget, out);

  delete foundAdv_;
  foundAdv_ = nullptr;
  found_ = false;
  return ok;
}

bool TuissESPTransport::scanForTarget() {
  NimBLEScan* scan = NimBLEDevice::getScan();
  if (!scan) {
    Serial.println("Scan unavailable");
    return false;
  }

  scan->stop();
  scan->clearResults();
  scan->setScanCallbacks(scanCallbacks_, true);
  scan->setActiveScan(true);
  scan->setInterval(45);
  scan->setWindow(15);
  scan->setDuplicateFilter(false);

  Serial.printf("Scanning up to %lu ms (continuous)... wake/move blind now\n",
                static_cast<unsigned long>(kScanTimeoutMs));

  if (!scan->start(0, true)) {
    Serial.println("Scan start failed");
    return false;
  }

  const uint32_t startMs = millis();
  uint32_t lastBeat = 0;

  while (!found_ && (millis() - startMs) < kScanTimeoutMs) {
    const uint32_t now = millis();
    if ((now - lastBeat) >= 1000) {
      Serial.print(".");
      lastBeat = now;
    }
    delay(10);
  }

  Serial.println();
  scan->stop();

  if (!found_ || !foundAdv_) {
    Serial.println("Scan timeout. Target not found.");
    return false;
  }

  return true;
}

void TuissESPTransport::handleScanResult(const NimBLEAdvertisedDevice& adv) {
  if (found_) {
    return;
  }

  const char* expectedName = TuissESPProtocol::modelNameFor(currentModel_);
  const bool nameMatch =
      adv.haveName() && (adv.getName() == std::string(expectedName ? expectedName : ""));

  bool blindIdMatch = false;
  if (adv.haveManufacturerData()) {
    const std::string manufacturerData = adv.getManufacturerData();
    blindIdMatch = TuissESPProtocol::blindIdContainedInManufacturerData(
        reinterpret_cast<const uint8_t*>(manufacturerData.data()),
        manufacturerData.size(),
        currentBlindId_);
  }

  if (!(nameMatch && blindIdMatch)) {
    return;
  }

  Serial.println("\nFOUND TARGET (live advert):");
  Serial.printf("  Addr=%s\n", adv.getAddress().toString().c_str());
  Serial.printf("  Type=%s\n", adv.getAddressType() == BLE_ADDR_RANDOM ? "RANDOM" : "PUBLIC");
  Serial.printf("  RSSI=%d\n", adv.getRSSI());
  Serial.printf("  Connectable=%s\n", adv.isConnectable() ? "YES" : "NO");

  if (adv.haveName()) {
    Serial.printf("  Name=%s\n", adv.getName().c_str());
  }

  if (adv.haveManufacturerData()) {
    const std::string manufacturerData = adv.getManufacturerData();
    Serial.print("  Mfg=");
    TuissESPProtocol::printHex(
        Serial,
        reinterpret_cast<const uint8_t*>(manufacturerData.data()),
        manufacturerData.size());
    Serial.println();
  }

  foundAdv_ = new NimBLEAdvertisedDevice(adv);
  found_ = true;
}

bool TuissESPTransport::runSession(const NimBLEAdvertisedDevice& adv,
                                   const std::string& commandHex,
                                   DecodeTarget decodeTarget,
                                   SessionResult& out) {
  NimBLEClient* client = NimBLEDevice::createClient(adv.getAddress());
  if (!client) {
    return false;
  }

  Serial.printf("Connecting to %s type=%s\n",
                adv.getAddress().toString().c_str(),
                adv.getAddressType() == BLE_ADDR_RANDOM ? "RANDOM" : "PUBLIC");

  if (!connectWithRetryNoMtu(client, adv)) {
    Serial.printf("Connect failed. LastError=%d\n", client->getLastError());
    NimBLEDevice::deleteClient(client);
    return false;
  }

  Serial.println("Connected.");

  if (kPrintGattDump) {
    dumpGattTree(client);
  }

  NimBLERemoteCharacteristic* writeCharacteristic = nullptr;
  NimBLERemoteCharacteristic* notifyCharacteristic = nullptr;
  if (!findWriteNotify(client, writeCharacteristic, notifyCharacteristic)) {
    Serial.println("Tuiss chars not found.");
    client->disconnect();
    NimBLEDevice::deleteClient(client);
    return false;
  }

  clearNotifyFrames();
  activeTransport_ = this;

  const bool subscribeOk = notifyCharacteristic->subscribe(true, onNotifyCB);
  Serial.printf("subscribe: %s\n", subscribeOk ? "OK" : "FAIL");
  if (!subscribeOk) {
    activeTransport_ = nullptr;
    client->disconnect();
    NimBLEDevice::deleteClient(client);
    return false;
  }

  if (!writeCharacteristic->writeValue(
          const_cast<uint8_t*>(TuissESPProtocol::keepaliveBytes()),
          TuissESPProtocol::keepaliveLength(),
          true)) {
    Serial.println("keepalive write FAIL");
    activeTransport_ = nullptr;
    client->disconnect();
    NimBLEDevice::deleteClient(client);
    return false;
  }

  {
    const std::vector<uint8_t> timestampBytes =
        TuissESPProtocol::hexToBytes(TuissESPProtocol::buildTimestampCommand());
    if (!writeCharacteristic->writeValue(
            const_cast<uint8_t*>(timestampBytes.data()),
            timestampBytes.size(),
            true)) {
      Serial.println("timestamp write FAIL");
      activeTransport_ = nullptr;
      client->disconnect();
      NimBLEDevice::deleteClient(client);
      return false;
    }
  }

  {
    const std::vector<uint8_t> commandBytes = TuissESPProtocol::hexToBytes(commandHex);
    Serial.print("write cmd: ");
    Serial.println(commandHex.c_str());
    if (!writeCharacteristic->writeValue(
            const_cast<uint8_t*>(commandBytes.data()),
            commandBytes.size(),
            true)) {
      Serial.println("cmd write FAIL");
      activeTransport_ = nullptr;
      client->disconnect();
      NimBLEDevice::deleteClient(client);
      return false;
    }
  }

  out.commandSent = true;
  out.responseValid = waitForDesiredFrame(decodeTarget, out);

  if (decodeTarget == DecodeTarget::Position) {
    if (out.responseValid) {
      Serial.print("[POS] open=");
      Serial.print(out.position.openPercent, 1);
      Serial.println("%");
    } else {
      Serial.println("[POS] timeout (no position frame)");
    }
  } else if (decodeTarget == DecodeTarget::Battery) {
    if (out.responseValid) {
      Serial.print("[BAT] ");
      Serial.println(out.battery.state == TuissBatteryState::Low ? "LOW" : "GOOD");
    } else {
      Serial.println("[BAT] UNKNOWN (no battery frame)");
    }
  }

  activeTransport_ = nullptr;
  client->disconnect();
  NimBLEDevice::deleteClient(client);
  Serial.println("Disconnected.");

  return decodeTarget == DecodeTarget::None ? true : out.responseValid;
}

bool TuissESPTransport::connectWithRetryNoMtu(NimBLEClient* client,
                                              const NimBLEAdvertisedDevice& adv) {
  client->setConnectTimeout(kConnectTimeoutMs);
  delay(120);

  bool ok = client->connect(&adv, true, false, false);
  if (!ok && client->getLastError() == 2) {
    Serial.println("LastError=2 -> cancelConnect + retry");
    client->cancelConnect();
    delay(250);
    ok = client->connect(&adv, true, false, false);
  }

  return ok;
}

bool TuissESPTransport::findWriteNotify(NimBLEClient* client,
                                        NimBLERemoteCharacteristic*& outWrite,
                                        NimBLERemoteCharacteristic*& outNotify) {
  outWrite = nullptr;
  outNotify = nullptr;

  const auto services = client->getServices(true);
  for (auto* service : services) {
    if (!service) {
      continue;
    }

    const auto characteristics = service->getCharacteristics(true);
    for (auto* characteristic : characteristics) {
      if (!characteristic) {
        continue;
      }

      const NimBLEUUID uuid = characteristic->getUUID();
      if (!outWrite && uuid.equals(TuissESPProtocol::writeUuid())) {
        outWrite = characteristic;
      }
      if (!outNotify && uuid.equals(TuissESPProtocol::notifyUuid())) {
        outNotify = characteristic;
      }
    }
  }

  Serial.printf("find: write=%s notify=%s\n", outWrite ? "OK" : "NULL", outNotify ? "OK" : "NULL");
  return outWrite && outNotify;
}

void TuissESPTransport::clearNotifyFrames() {
  notifyFrameWriteIndex_ = 0;
  notifyFrameCount_ = 0;
  notifySequence_ = 0;

  for (size_t i = 0; i < kNotifyFrameCount; ++i) {
    notifyFrames_[i] = NotifyFrame();
  }
}

void TuissESPTransport::pushNotifyFrame(const uint8_t* data, size_t len) {
  if (!data) {
    return;
  }

  NotifyFrame& frame = notifyFrames_[notifyFrameWriteIndex_];
  frame.valid = true;
  frame.length = len > kNotifyFrameMaxLength ? kNotifyFrameMaxLength : len;
  frame.timestampMs = millis();
  memcpy(frame.data, data, frame.length);

  notifyFrameWriteIndex_ = (notifyFrameWriteIndex_ + 1) % kNotifyFrameCount;
  if (notifyFrameCount_ < kNotifyFrameCount) {
    ++notifyFrameCount_;
  }
  ++notifySequence_;

  Serial.print("[NOTIFY] ");
  TuissESPProtocol::printHex(Serial, frame.data, frame.length);
  Serial.println();
}

bool TuissESPTransport::waitForAnyNotify(uint32_t timeoutMs, uint32_t startingSequence) {
  const uint32_t startMs = millis();
  while ((millis() - startMs) < timeoutMs) {
    if (notifySequence_ != startingSequence) {
      return true;
    }
    delay(10);
  }
  return false;
}

bool TuissESPTransport::waitForDesiredFrame(DecodeTarget decodeTarget, SessionResult& out) {
  if (decodeTarget == DecodeTarget::None) {
    const uint32_t startingSequence = notifySequence_;
    static_cast<void>(waitForAnyNotify(kFrameWaitTotalMs, startingSequence));
    return true;
  }

  const uint32_t startMs = millis();
  uint32_t observedSequence = notifySequence_;

  while ((millis() - startMs) < kFrameWaitTotalMs) {
    if (!waitForAnyNotify(kFrameWaitSliceMs, observedSequence)) {
      continue;
    }

    observedSequence = notifySequence_;

    if (decodeTarget == DecodeTarget::Position) {
      if (decodeNewestPosition(out.position)) {
        return true;
      }
    } else if (decodeTarget == DecodeTarget::Battery) {
      if (decodeNewestBattery(out.battery)) {
        return true;
      }
    }
  }

  return false;
}

bool TuissESPTransport::decodeNewestPosition(PositionResult& out) const {
  for (size_t offset = 0; offset < notifyFrameCount_; ++offset) {
    const size_t index =
        (notifyFrameWriteIndex_ + kNotifyFrameCount - 1 - offset) % kNotifyFrameCount;
    const NotifyFrame& frame = notifyFrames_[index];
    if (!frame.valid) {
      continue;
    }
    if (TuissESPProtocol::decodePositionFromFrame(frame.data, frame.length, out)) {
      return true;
    }
  }
  return false;
}

bool TuissESPTransport::decodeNewestBattery(BatteryResult& out) const {
  for (size_t offset = 0; offset < notifyFrameCount_; ++offset) {
    const size_t index =
        (notifyFrameWriteIndex_ + kNotifyFrameCount - 1 - offset) % kNotifyFrameCount;
    const NotifyFrame& frame = notifyFrames_[index];
    if (!frame.valid) {
      continue;
    }
    if (TuissESPProtocol::decodeBatteryFromFrame(frame.data, frame.length, out)) {
      return true;
    }
  }
  return false;
}

void TuissESPTransport::onNotifyCB(NimBLERemoteCharacteristic*, uint8_t* data, size_t len, bool) {
  if (activeTransport_) {
    activeTransport_->pushNotifyFrame(data, len);
  }
}
