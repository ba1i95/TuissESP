#include <Arduino.h>
#include <TuissESP.h>

static TuissESP blind(TuissModel::TS5001, "C3:C2:AD:D3:DD:BF");

static void requestBattery() {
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

void setup() {
  Serial.begin(115200);
  delay(800);

  Serial.println();
  Serial.println("TuissESP GetBattery");
  Serial.println("Press enter or type b to request the battery state.");
  Serial.println("Battery is binary only: Good, Low, or Unknown.");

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
    requestBattery();
  }
}
