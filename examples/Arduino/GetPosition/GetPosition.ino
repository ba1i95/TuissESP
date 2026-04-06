#include <Arduino.h>
#include <TuissESP.h>

static TuissESP blind(TuissModel::TS5001, "C3:C2:AD:D3:DD:BF");

static void requestPosition() {
  PositionResult position;
  if (!blind.getPosition(position)) {
    Serial.println("Position request failed");
    return;
  }

  Serial.printf("Position: %.1f%% OPEN\n", position.openPercent);
}

void setup() {
  Serial.begin(115200);
  delay(800);

  Serial.println();
  Serial.println("TuissESP GetPosition");
  Serial.println("Press enter or type p to request the blind position.");
  Serial.println("Public API semantics: 0 = closed, 100 = open.");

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
    requestPosition();
  }
}
