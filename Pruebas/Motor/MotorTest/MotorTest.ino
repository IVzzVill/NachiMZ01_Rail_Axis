// Prueba independiente del motor del riel.
// No usa NACHI ni relevadores.
// Comandos por Monitor Serial: F=adelante, B=atras, S=stop.

#define M1PWM 5
#define M1DIR 18

const uint8_t TEST_PWM = 180;  // velocidad baja para la primera prueba

void detenerMotor() {
  analogWrite(M1PWM, 0);
  Serial.println("MOTOR STOP");
}

void setup() {
  Serial.begin(115200);

  pinMode(M1PWM, OUTPUT);
  pinMode(M1DIR, OUTPUT);
  detenerMotor();

  Serial.println();
  Serial.println("PRUEBA MOTOR DEL RIEL");
  Serial.println("F = adelante | B = atras | S = detener");
  Serial.println("Velocidad PWM inicial: 70/255");
}

void loop() {
  if (!Serial.available()) return;

  char comando = Serial.read();

  if (comando == 'F' || comando == 'f') {
    digitalWrite(M1DIR, HIGH);
    analogWrite(M1PWM, TEST_PWM);
    Serial.println("MOTOR ADELANTE");
  } else if (comando == 'B' || comando == 'b') {
    digitalWrite(M1DIR, LOW);
    analogWrite(M1PWM, TEST_PWM);
    Serial.println("MOTOR ATRAS");
  } else if (comando == 'S' || comando == 's') {
    detenerMotor();
  }
}
