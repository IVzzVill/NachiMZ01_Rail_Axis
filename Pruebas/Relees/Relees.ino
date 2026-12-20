// Decodificador de prueba de comandos NACHI.
// No mueve el motor y no activa relevadores.

#define CMD_A_PIN 25  // O1: NACHI Y0132 / señal lógica 101
#define CMD_B_PIN 32  // O2: NACHI Y0133 / señal lógica 102
#define STB_PIN   33  // O3: NACHI Y0134 / señal lógica 103

void setup() {
  Serial.begin(115200);

  // La salida PC817 es activa en LOW.
  pinMode(CMD_A_PIN, INPUT_PULLUP);
  pinMode(CMD_B_PIN, INPUT_PULLUP);
  pinMode(STB_PIN, INPUT_PULLUP);

  Serial.println();
  Serial.println("DECODIFICADOR NACHI -> ESP32");
  Serial.println("Entradas activas en LOW: 0 = activo, 1 = inactivo");
  Serial.println("STB activo: 00=HOME, 01=P1, 10=P2, 11=P3");
}

void loop() {
  const int rawA = digitalRead(CMD_A_PIN);
  const int rawB = digitalRead(CMD_B_PIN);
  const int rawStb = digitalRead(STB_PIN);

  // Convertimos la lógica activa en LOW a bits normales: 1 = activo.
  const int bitA = (rawA == LOW) ? 1 : 0;
  const int bitB = (rawB == LOW) ? 1 : 0;
  const bool strobe = (rawStb == LOW);

  Serial.print("raw A(D25)=");
  Serial.print(rawA);
  Serial.print(" B(D32)=");
  Serial.print(rawB);
  Serial.print(" STB(D33)=");
  Serial.print(rawStb);
  Serial.print(" | ");

  if (!strobe) {
    Serial.println("STB inactivo");
  } else {
    const int command = (bitA << 1) | bitB;
    Serial.print("STB activo -> ");

    switch (command) {
      case 0:
        Serial.println("HOME");
        break;
      case 1:
        Serial.println("P1");
        break;
      case 2:
        Serial.println("P2");
        break;
      case 3:
        Serial.println("P3");
        break;
    }
  }

  delay(250);
}
