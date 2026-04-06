#include <Arduino.h>
#include <TuissESP.h>

static TuissESP blind(TuissModel::TS5001, "C3:C2:AD:D3:DD:BF");

static void printHelp() {
  Serial.println();
  Serial.println("TS5001_Full");
  Serial.println("Public API position semantics:");
  Serial.println("  0   = fully closed");
  Serial.println("  100 = fully open");
  Serial.println("Commands:");
  delay(10);

  Serial.println("  o               => open");
  Serial.println("  c               => close");
  Serial.println("  pNN             => set open percent NN (0-100)");
  Serial.println("  s               => stop");
  Serial.println("  gp              => get position");
  Serial.println("  gb              => get battery");
  delay(10);

  Serial.println("  spd slow        => set speed slow");
  Serial.println("  spd comfort     => set speed comfort");
  Serial.println("  spd standard    => set speed standard");
  delay(10);

  Serial.println("  lu              => limits move up");
  Serial.println("  ld              => limits move down");
  Serial.println("  lU              => limits step up");
  Serial.println("  lD              => limits step down");
  Serial.println("  li              => limits initialise");
  Serial.println("  ll              => limits set");
  Serial.println("  ls              => limits stop");
  Serial.println();
}

static int clampInt(int value, int lo, int hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}

static void printCapabilities() {
  const ModelCapabilities& caps = blind.capabilities();
  Serial.printf("Model: %s\n", caps.modelName);
  Serial.printf("Speed control: %s\n", caps.supportsSpeedControl ? "YES" : "NO");
  Serial.printf("Limits: %s\n", caps.supportsLimits ? "YES" : "NO");
  Serial.printf("Verified by TuissESP: %s\n", caps.verifiedByTuissESP ? "YES" : "NO");
}

static void printPosition() {
  PositionResult position;
  if (!blind.getPosition(position)) {
    Serial.println("FAILED");
    return;
  }

  Serial.print("[POS] open=");
  Serial.print(position.openPercent, 1);
  Serial.println("%");
}

static void printBattery() {
  BatteryResult battery;
  if (!blind.getBattery(battery)) {
    Serial.println("FAILED");
    return;
  }

  Serial.print("[BAT] ");
  if (battery.state == TuissBatteryState::Good) {
    Serial.println("GOOD");
  } else if (battery.state == TuissBatteryState::Low) {
    Serial.println("LOW");
  } else {
    Serial.println("UNKNOWN");
  }
}

void setup() {
  Serial.begin(115200);
  delay(800);

  Serial.println();
  Serial.println("TS5001 ready. Type 'h' for help.");
  Serial.println("Blind ID must be the MAC printed on the blind label/bracket.");
  Serial.println("Discovery requires BOTH model-name match and blind-ID match.");

  if (!blind.begin()) {
    Serial.println("begin() failed");
    return;
  }

  printCapabilities();
}

void loop() {
  if (!Serial.available()) {
    delay(10);
    return;
  }

  String line = Serial.readStringUntil('\n');
  line.trim();
  if (!line.length()) {
    return;
  }

  if (line == "h" || line == "?" || line == "help") {
    printHelp();
    return;
  }

  bool ok = false;

  if (line == "o") {
    ok = blind.open();
  } else if (line == "c") {
    ok = blind.close();
  } else if (line == "s") {
    ok = blind.stop();
  } else if (line == "gp") {
    printPosition();
    return;
  } else if (line == "gb") {
    printBattery();
    return;
  } else if (line.startsWith("p")) {
    const int value = clampInt(line.substring(1).toInt(), 0, 100);
    ok = blind.setOpenPercent(static_cast<uint8_t>(value));
  } else if (line == "spd slow") {
    ok = blind.setSpeedSlow();
  } else if (line == "spd comfort") {
    ok = blind.setSpeedComfort();
  } else if (line == "spd standard") {
    ok = blind.setSpeedStandard();
  } else if (line == "lu") {
    ok = blind.limitsMoveUp();
  } else if (line == "ld") {
    ok = blind.limitsMoveDown();
  } else if (line == "lU") {
    ok = blind.limitsStepUp();
  } else if (line == "lD") {
    ok = blind.limitsStepDown();
  } else if (line == "ls") {
    ok = blind.limitsStop();
  } else if (line == "ll") {
    ok = blind.limitsSet();
  } else if (line == "li") {
    ok = blind.limitsInitialise();
  } else {
    Serial.println("Unknown command. Type 'h' for help.");
    return;
  }

  Serial.println(ok ? "OK" : "FAILED");
}
