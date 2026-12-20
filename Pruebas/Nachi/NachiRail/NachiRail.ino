// Control NACHI -> ESP32 -> riel
// Señales NACHI mediante optoacoplador, activas en LOW:
// Y0132/logica 101 -> O1 -> D25 = A
// Y0133/logica 102 -> O2 -> D32 = B
// Y0134/logica 103 -> O3 -> D33 = STB
// Comandos: STB + AB: 00=HOME, 01=P1, 10=P2, 11=P3

#include <Arduino.h>

// Puente H MC33926
#define M1PWM 5
#define M1DIR 18

// Entradas NACHI desde el JTMOPTO4C
#define CMD_A_PIN 25
#define CMD_B_PIN 32
#define STB_PIN   33

// Encoder y sensores del riel, según THERIEL.ino
#define ENCODER_A 34
#define ENCODER_B 35
#define SENSOR_IZQ 26
#define SENSOR_DER 27

// Calibracion manual:
// punto fisico 0 = posicion software 0
// punto fisico 100 = aproximadamente +5090 pulsos
const long RAIL_MIN_TICKS = 0;
const long RAIL_MAX_TICKS = 5090;

// Posiciones de ejemplo repartidas en el recorrido.
const long P1_TICKS = 1697;
const long P2_TICKS = 3393;
const long P3_TICKS = 5090;

// Posiciones estimadas por tiempo desde cero; no son limites fisicos.
const long P1_MS = 5000;
const long P2_MS = 10000;
const long P3_MS = 15000;
long posicionTiempoMs = 0;

uint8_t MOVE_PWM = 180;
const unsigned long MOVE_TIMEOUT_MS = 15000;

volatile long posicionActual = 0;
// El usuario coloca mecanicamente el riel en 0 antes de encender.
bool homed = true;
bool ultimoSTB = false;

void IRAM_ATTR contarPulsos() {
  if (digitalRead(ENCODER_B) == HIGH) posicionActual++;
  else posicionActual--;
}

long leerPosicion() {
  noInterrupts();
  long p = posicionActual;
  interrupts();
  return p;
}

void fijarPosicion(long p) {
  noInterrupts();
  posicionActual = p;
  interrupts();
}

// La posicion usada por el control es la distancia desde 0.
// El signo real del encoder no importa para esta etapa.
long distanciaDesdeCero() {
  long raw = leerPosicion();
  return raw < 0 ? -raw : raw;
}

bool limiteIzq() { return digitalRead(SENSOR_IZQ) == LOW; }
bool limiteDer() { return digitalRead(SENSOR_DER) == LOW; }

void detenerMotor() {
  analogWrite(M1PWM, 0);
}

void moverManualAdelante() {
  homed = false; // El movimiento manual invalida la posicion estimada.
  // F: regreso hacia el punto 0.
  digitalWrite(M1DIR, HIGH);
  analogWrite(M1PWM, MOVE_PWM);
  Serial.print("MANUAL F - PWM=");
  Serial.println(MOVE_PWM);
}

void moverManualAtras() {
  homed = false;
  // B: avance desde 0 hacia 100.
  digitalWrite(M1DIR, LOW);
  analogWrite(M1PWM, MOVE_PWM);
  Serial.print("MANUAL B - PWM=");
  Serial.println(MOVE_PWM);
}

void imprimirEstado() {
  Serial.print("Tiempo estimado desde cero (ms)=");
  Serial.println(posicionTiempoMs);
  Serial.print("Posicion=");
  Serial.print(distanciaDesdeCero());
  Serial.print(" raw=");
  Serial.print(leerPosicion());
  Serial.print(" homed=");
  Serial.print(homed ? "SI" : "NO");
  Serial.print(" limites IZQ=");
  Serial.print(limiteIzq() ? "ON" : "OFF");
  Serial.print(" DER=");
  Serial.println(limiteDer() ? "ON" : "OFF");
}

bool hacerHome() {
  // HOME logico: el usuario ya coloca el riel en el punto fisico 0.
  // No mueve el motor ni depende de sensores de limite.
  Serial.println("NACHI: HOME logico, posicion=0");
  detenerMotor();
  fijarPosicion(0);
  posicionTiempoMs = 0;
  homed = true;
  Serial.println("HOME terminado. Posicion=0");
  return true;
}

/* Control por encoder conservado para retomarlo cuando se repare.
bool moverAEncoder(long objetivo) {
  if (!homed) {
    Serial.println("IGNORADO: primero ejecuta HOME");
    return false;
  }

  if (objetivo < RAIL_MIN_TICKS || objetivo > RAIL_MAX_TICKS) {
    Serial.print("IGNORADO: objetivo fuera de soft limits [");
    Serial.print(RAIL_MIN_TICKS);
    Serial.print(", ");
    Serial.print(RAIL_MAX_TICKS);
    Serial.println("]");
    return false;
  }

  long actual = distanciaDesdeCero();
  if (objetivo == actual) {
    Serial.println("Ya esta en el objetivo");
    return true;
  }

  bool hacia100 = objetivo > actual;

  // B (LOW) lleva del 0 hacia el 100; F (HIGH) regresa al 0.
  digitalWrite(M1DIR, hacia100 ? LOW : HIGH);
  Serial.print("Moviendo a ");
  Serial.println(objetivo);

  unsigned long inicio = millis();
  unsigned long ultimoReporte = inicio;
  while (true) {
    actual = distanciaDesdeCero();

    if (millis() - ultimoReporte >= 1000) {
      ultimoReporte = millis();
      Serial.print("Movimiento: posicion=");
      Serial.print(actual);
      Serial.print(" raw=");
      Serial.print(leerPosicion());
      Serial.print(" objetivo=");
      Serial.println(objetivo);
    }

    if ((hacia100 && actual >= RAIL_MAX_TICKS) ||
        (!hacia100 && actual <= RAIL_MIN_TICKS)) {
      detenerMotor();
      Serial.println("SOFT LIMIT alcanzado");
      return false;
    }

    if ((hacia100 && actual >= objetivo) ||
        (!hacia100 && actual <= objetivo)) {
      break;
    }

    if (millis() - inicio > MOVE_TIMEOUT_MS) {
      detenerMotor();
      homed = false;
      Serial.print("ERROR: timeout. Posicion=");
      Serial.print(actual);
      Serial.print(" raw=");
      Serial.print(leerPosicion());
      Serial.print(" objetivo=");
      Serial.println(objetivo);
      return false;
    }

    analogWrite(M1PWM, MOVE_PWM);
    delay(5);
  }

  detenerMotor();
  Serial.print("Objetivo alcanzado. Posicion=");
  Serial.println(leerPosicion());
  return true;
}

*/

bool moverA(long objetivoMs) {
  if (!homed) {
    Serial.println("Posicion desconocida: colocar fisicamente en cero y enviar Z");
    return false;
  }
  if (objetivoMs < 0 || objetivoMs > P3_MS) return false;
  long delta = objetivoMs - posicionTiempoMs;
  if (delta == 0) { Serial.println("Ya esta en el objetivo estimado"); return true; }
  bool hacia100 = delta > 0;
  unsigned long duracion = (unsigned long)(hacia100 ? delta : -delta);
  digitalWrite(M1DIR, hacia100 ? LOW : HIGH);
  Serial.print("Movimiento temporizado ms=");
  Serial.println(duracion);
  unsigned long inicio = millis();
  analogWrite(M1PWM, MOVE_PWM);
  while (millis() - inicio < duracion) {
    if (Serial.available()) {
      char c = Serial.read();
      if (c == 'S' || c == 's') {
        detenerMotor();
        homed = false;
        Serial.println("STOP: posicion desconocida, colocar en cero y enviar Z");
        return false;
      }
    }
    delay(5);
  }
  detenerMotor();
  posicionTiempoMs = objetivoMs;
  Serial.print("Terminado. Tiempo estimado desde cero (ms)=");
  Serial.println(posicionTiempoMs);
  return true;
}

void ejecutarComandoNachi() {
  // PC817 activo en LOW: LOW se convierte en bit activo 1.
  int a = digitalRead(CMD_A_PIN) == LOW ? 1 : 0;
  int b = digitalRead(CMD_B_PIN) == LOW ? 1 : 0;
  int comando = (a << 1) | b;

  Serial.print("NACHI recibido A=");
  Serial.print(a);
  Serial.print(" B=");
  Serial.print(b);
  Serial.print(" -> ");

  switch (comando) {
    case 0:
      Serial.println("HOME");
      hacerHome();
      break;
    case 1:
      Serial.println("P1");
      moverA(P1_MS);
      break;
    case 2:
      Serial.println("P2");
      moverA(P2_MS);
      break;
    case 3:
      Serial.println("P3");
      moverA(P3_MS);
      break;
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(M1PWM, OUTPUT);
  pinMode(M1DIR, OUTPUT);
  detenerMotor();

  pinMode(CMD_A_PIN, INPUT_PULLUP);
  pinMode(CMD_B_PIN, INPUT_PULLUP);
  pinMode(STB_PIN, INPUT_PULLUP);

  pinMode(ENCODER_A, INPUT);
  pinMode(ENCODER_B, INPUT);
  attachInterrupt(digitalPinToInterrupt(ENCODER_A), contarPulsos, RISING);

  pinMode(SENSOR_IZQ, INPUT);
  pinMode(SENSOR_DER, INPUT);

  // El punto fisico 0 debe estar colocado antes de encender la ESP32.
  fijarPosicion(0);
  posicionTiempoMs = 0;
  homed = true;
  // Requiere que STB pase por inactivo antes del primer comando.
  ultimoSTB = true;

  Serial.println();
  Serial.println("CONTROL NACHI -> RIEL LISTO");
  Serial.println("STB+AB: 00=HOME, 01=P1, 10=P2, 11=P3");
  Serial.println("Control temporizado: P1=5s P2=10s P3=15s desde cero");
  Serial.println("ADVERTENCIA: sin limites por encoder en este modo");
  Serial.println("El riel debe arrancar fisicamente en 0");
  Serial.println("Calibracion: F/B mueve, S detiene, Z fija cero, T lee ticks, V n cambia PWM");
  imprimirEstado();
}

void loop() {
  bool stbActivo = digitalRead(STB_PIN) == LOW;

  // Ejecuta una sola vez por cada activacion de STB.
  if (stbActivo && !ultimoSTB) {
    ejecutarComandoNachi();
  }
  ultimoSTB = stbActivo;

  // Comandos manuales de diagnostico por Monitor Serial.
  if (Serial.available()) {
    String s = Serial.readStringUntil('\n');
    s.trim();
    if (s.equalsIgnoreCase("F")) moverManualAdelante();
    else if (s.equalsIgnoreCase("B")) moverManualAtras();
    else if (s.equalsIgnoreCase("S")) detenerMotor();
    else if (s.equalsIgnoreCase("Z")) {
      detenerMotor();
      fijarPosicion(0);
      posicionTiempoMs = 0;
      homed = true;
      Serial.println("CERO CALIBRADO: posicion=0");
    }
    else if (s.equalsIgnoreCase("T")) imprimirEstado();
    else if (s.equalsIgnoreCase("H")) hacerHome();
    else if (s.equalsIgnoreCase("STATUS")) imprimirEstado();
    else if (s.startsWith("P1")) moverA(P1_MS);
    else if (s.startsWith("P2")) moverA(P2_MS);
    else if (s.startsWith("P3")) moverA(P3_MS);
    else if (s.startsWith("V") || s.startsWith("v")) {
      s.remove(0, 1);
      s.trim();
      int nuevoPWM = s.toInt();
      if (nuevoPWM >= 0 && nuevoPWM <= 255) {
        MOVE_PWM = (uint8_t)nuevoPWM;
        Serial.print("PWM configurado=");
        Serial.println(MOVE_PWM);
      } else {
        Serial.println("PWM invalido. Usa V 0..255");
      }
    }
  }
}
