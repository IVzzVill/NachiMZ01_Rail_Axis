// Calibracion manual del riel.
// No usa NACHI ni relevadores.
// Comandos por Monitor Serial (115200, final de linea: Nueva linea):
// F = adelante, B = atras, S = stop, Z = poner posicion actual en cero,
// T = mostrar posicion, V 0..255 = cambiar PWM.

#include <Arduino.h>

#define M1PWM 5
#define M1DIR 18

#define ENCODER_A 34
#define ENCODER_B 35

volatile long ticks = 0;
uint8_t pwmActual = 180;
char direccionActual = 'S';
unsigned long ultimoReporte = 0;

void IRAM_ATTR contarPulsos() {
  if (digitalRead(ENCODER_B) == HIGH) ticks++;
  else ticks--;
}

long leerTicks() {
  noInterrupts();
  long valor = ticks;
  interrupts();
  return valor;
}

void ponerTicks(long valor) {
  noInterrupts();
  ticks = valor;
  interrupts();
}

void detenerMotor() {
  analogWrite(M1PWM, 0);
  direccionActual = 'S';
  Serial.println("STOP");
}

void moverAdelante() {
  digitalWrite(M1DIR, HIGH);
  analogWrite(M1PWM, pwmActual);
  direccionActual = 'F';
  Serial.print("ADELANTE PWM=");
  Serial.println(pwmActual);
}

void moverAtras() {
  digitalWrite(M1DIR, LOW);
  analogWrite(M1PWM, pwmActual);
  direccionActual = 'B';
  Serial.print("ATRAS PWM=");
  Serial.println(pwmActual);
}

void imprimirEstado() {
  Serial.print("TICKS=");
  Serial.print(leerTicks());
  Serial.print(" PWM=");
  Serial.print(pwmActual);
  Serial.print(" DIR=");
  Serial.println(direccionActual);
}

void procesarComando(String comando) {
  comando.trim();
  if (comando.length() == 0) return;

  if (comando.equalsIgnoreCase("F")) {
    moverAdelante();
  } else if (comando.equalsIgnoreCase("B")) {
    moverAtras();
  } else if (comando.equalsIgnoreCase("S")) {
    detenerMotor();
  } else if (comando.equalsIgnoreCase("Z")) {
    detenerMotor();
    ponerTicks(0);
    Serial.println("CERO CALIBRADO: TICKS=0");
  } else if (comando.equalsIgnoreCase("T")) {
    imprimirEstado();
  } else if (comando.startsWith("V") || comando.startsWith("v")) {
    comando.remove(0, 1);
    comando.trim();
    int nuevoPWM = comando.toInt();
    if (nuevoPWM >= 0 && nuevoPWM <= 255) {
      pwmActual = (uint8_t)nuevoPWM;
      if (direccionActual == 'F') moverAdelante();
      else if (direccionActual == 'B') moverAtras();
      else imprimirEstado();
    } else {
      Serial.println("PWM invalido. Usa V 0..255");
    }
  } else {
    Serial.println("Comando invalido: usa F, B, S, Z, T o V 0..255");
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(M1PWM, OUTPUT);
  pinMode(M1DIR, OUTPUT);
  analogWrite(M1PWM, 0);

  pinMode(ENCODER_A, INPUT);
  pinMode(ENCODER_B, INPUT);
  attachInterrupt(digitalPinToInterrupt(ENCODER_A), contarPulsos, RISING);

  Serial.println();
  Serial.println("CALIBRACION DEL RIEL LISTA");
  Serial.println("F=adelante | B=atras | S=stop | Z=cero | T=estado | V 0..255=PWM");
  Serial.println("PWM inicial=180");
  imprimirEstado();
}

void loop() {
  if (Serial.available()) {
    String comando = Serial.readStringUntil('\n');
    procesarComando(comando);
  }

  if (millis() - ultimoReporte >= 500) {
    ultimoReporte = millis();
    imprimirEstado();
  }
}
