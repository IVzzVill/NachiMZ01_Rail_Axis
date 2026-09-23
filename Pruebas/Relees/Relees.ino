#define RELE_1 32
#define RELE_2 33

void setup() {
  pinMode(RELE_1, OUTPUT);
  pinMode(RELE_2, OUTPUT);

  // Relés apagados al iniciar
  digitalWrite(RELE_1, HIGH);
  digitalWrite(RELE_2, HIGH);
}

void loop() {
  // Relé 1 ON
  digitalWrite(RELE_1, LOW);
  delay(1000);

  // Relé 1 OFF
  digitalWrite(RELE_1, HIGH);
  delay(1000);

  // Relé 2 ON
  digitalWrite(RELE_2, LOW);
  delay(1000);

  // Relé 2 OFF
  digitalWrite(RELE_2, HIGH);
  delay(1000);
}