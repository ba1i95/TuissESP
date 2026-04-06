#include <Arduino.h>
#include <TuissESP.h>

static TuissESP blind(TuissModel::TS5001, "C3:C2:AD:D3:DD:BF");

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
  Serial.println("TuissESP BasicControl");
  Serial.println("Blind ID must be the MAC printed on the blind label/bracket.");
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
