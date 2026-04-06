#include <Arduino.h>
#include <TuissESP.h>

// Edit these placeholders for your blind and board setup.
static constexpr TuissModel kBlindModel = TuissModel::TS5001;
static const char* kBlindIdMac = "C3:C2:AD:D3:DD:BF";

#if !defined(TUISSESP_EXAMPLE_BASIC_CONTROL) && \
    !defined(TUISSESP_EXAMPLE_GET_POSITION) && \
    !defined(TUISSESP_EXAMPLE_GET_BATTERY) && \
    !defined(TUISSESP_EXAMPLE_TS5001_FULL)
#error Select one of the example environments from platformio.ini.
#endif

static TuissESP blind(kBlindModel, kBlindIdMac);

static int clampInt(int value, int lo, int hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}

static void printPosition() {
  PositionResult position;
  if (!blind.getPosition(position)) {
    Serial.println("Position request failed");
    return;
  }

  Serial.printf("Position: %.1f%% OPEN\n", position.openPercent);
}

static void printBattery() {
  BatteryResult battery;
  if (!blind.getBattery(battery)) {
    Serial.println("Battery request failed");
    return;
  }

  if (battery.state == TuissBatteryState::Good) {
    Serial.println("Battery state: GOOD");
  } else if (battery.state == TuissBatteryState::Low) {
    Serial.println("Battery state: LOW");
  } else {
    Serial.println("Battery state: UNKNOWN");
  }
}

#if defined(TUISSESP_EXAMPLE_BASIC_CONTROL)

static void printHelp() {
  Serial.println();
  Serial.println("BasicControl");
  Serial.println("Type one of:");
  Serial.println("  o  => fully open");
  Serial.println("  c  => fully closed");
  Serial.println("  s  => stop");
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(800);

  Serial.println();
  Serial.println("TuissESP PlatformIO BasicControl");
  Serial.println("Edit kBlindModel and kBlindIdMac in src/main.cpp.");
  Serial.println("Blind ID must be the printed blind or motor ID MAC.");
  Serial.println("Discovery requires BOTH the model name and blind ID to match.");

  if (!blind.begin()) {
    Serial.println("begin() failed");
    return;
  }

  printHelp();
}

void loop() {
  if (!Serial.available()) {
    delay(10);
    return;
  }

  String line = Serial.readStringUntil('\n');
  line.trim();

  if (line == "o") {
    Serial.println(blind.open() ? "OK" : "FAILED");
  } else if (line == "c") {
    Serial.println(blind.close() ? "OK" : "FAILED");
  } else if (line == "s") {
    Serial.println(blind.stop() ? "OK" : "FAILED");
  } else {
    printHelp();
  }
}

#elif defined(TUISSESP_EXAMPLE_GET_POSITION)

void setup() {
  Serial.begin(115200);
  delay(800);

  Serial.println();
  Serial.println("TuissESP PlatformIO GetPosition");
  Serial.println("Edit kBlindModel and kBlindIdMac in src/main.cpp.");
  Serial.println("Press enter or type p to request the blind position.");

  if (!blind.begin()) {
    Serial.println("begin() failed");
  }
}

void loop() {
  if (!Serial.available()) {
    delay(10);
    return;
  }

  String line = Serial.readStringUntil('\n');
  line.trim();
  if (!line.length() || line == "p") {
    printPosition();
  }
}

#elif defined(TUISSESP_EXAMPLE_GET_BATTERY)

void setup() {
  Serial.begin(115200);
  delay(800);

  Serial.println();
  Serial.println("TuissESP PlatformIO GetBattery");
  Serial.println("Edit kBlindModel and kBlindIdMac in src/main.cpp.");
  Serial.println("Press enter or type b to request the battery state.");

  if (!blind.begin()) {
    Serial.println("begin() failed");
  }
}

void loop() {
  if (!Serial.available()) {
    delay(10);
    return;
  }

  String line = Serial.readStringUntil('\n');
  line.trim();
  if (!line.length() || line == "b") {
    printBattery();
  }
}

#elif defined(TUISSESP_EXAMPLE_TS5001_FULL)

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

static void printCapabilities() {
  const ModelCapabilities& caps = blind.capabilities();
  Serial.printf("Model: %s\n", caps.modelName);
  Serial.printf("Speed control: %s\n", caps.supportsSpeedControl ? "YES" : "NO");
  Serial.printf("Limits: %s\n", caps.supportsLimits ? "YES" : "NO");
  Serial.printf("Verified by TuissESP: %s\n", caps.verifiedByTuissESP ? "YES" : "NO");
}

static void printPositionLog() {
  PositionResult position;
  if (!blind.getPosition(position)) {
    Serial.println("FAILED");
    return;
  }

  Serial.print("[POS] open=");
  Serial.print(position.openPercent, 1);
  Serial.println("%");
}

static void printBatteryLog() {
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
  Serial.println("TuissESP PlatformIO TS5001_Full");
  Serial.println("Edit kBlindModel and kBlindIdMac in src/main.cpp.");
  Serial.println("Blind ID must be the printed blind or motor ID MAC.");
  Serial.println("Discovery requires BOTH model-name match and blind-ID match.");

  if (!blind.begin()) {
    Serial.println("begin() failed");
    return;
  }

  printCapabilities();
  printHelp();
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
    printPositionLog();
    return;
  } else if (line == "gb") {
    printBatteryLog();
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

#endif
