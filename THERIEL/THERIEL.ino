// Pines del motor
#define M1PWM 5   // Control de velocidad del motor
#define M1DIR 18  // Control de dirección del motor

// Pines del encoder
#define ENCODER_A 34 // Canal A del encoder
#define ENCODER_B 35 // Canal B del encoder

// Pines de sensores infrarrojos
#define SENSOR_IZQ 26
#define SENSOR_DER 27

// Parámetros de despegue
#define BACKOFF_PWM        180
#define BACKOFF_TICKS      15
#define BACKOFF_TIMEOUT_MS 4000

// Parámetros de homing
#define HOMING_PWM         160
// Dirección para ir HACIA el límite IZQ durante homing
#define HOMING_DIR_IZQ     HIGH
// calibrado empírico: ticks recorridos / mm recorridos.
#define TICKS_POR_MM  6.98f  

// Helper: mm a ticks (redondeo)
inline long mmATicks(long mm) {
    float ticks = mm * TICKS_POR_MM; // mm puede ser negativo
    long t = (long)((ticks >= 0) ? (ticks + 0.5f) : (ticks - 0.5f));
    return t;
}

volatile long posicionActual = 0;

// --- Encoder ISR ---
void IRAM_ATTR contarPulsos() {
    if (digitalRead(ENCODER_B) == HIGH) posicionActual++;
    else                               posicionActual--;
}

// --- Utilidades ---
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

// --- Sensores ---
inline bool obstaculoIzq() { return digitalRead(SENSOR_IZQ) == LOW; }
inline bool obstaculoDer() { return digitalRead(SENSOR_DER) == LOW; }
inline bool hayObstaculo() { return obstaculoIzq() || obstaculoDer(); }

// --- Despegue: si ambos sensores activos -> stop total (sin moverse) ---
void despegarDeLimite() {
    if (!hayObstaculo()) return;

    if (obstaculoIzq() && obstaculoDer()) {
        analogWrite(M1PWM, 0);
        Serial.println("Ambos sensores activos. Motor detenido, sin despegue.");
        return;
    }

    bool dirAdelante;
    if (obstaculoIzq()) {
        dirAdelante = false; // ATRÁS
    } else {
        dirAdelante = true;  // ADELANTE
        Serial.println("Despegue");
    }

    digitalWrite(M1DIR, dirAdelante ? HIGH : LOW);

    unsigned long t0 = millis();
    while (hayObstaculo()) {
        analogWrite(M1PWM, BACKOFF_PWM);
        if (millis() - t0 > BACKOFF_TIMEOUT_MS) {
            Serial.println("Despegue: TIMEOUT, deteniendo.");
            break;
        }
        delay(5);
    }

    if (!hayObstaculo()) {
        long pos0 = leerPosicion();
        while (labs(leerPosicion() - pos0) < BACKOFF_TICKS) {
            analogWrite(M1PWM, BACKOFF_PWM);
            if (millis() - t0 > BACKOFF_TIMEOUT_MS) break;
            delay(5);
        }
        Serial.print("Despegue completado. Posición: ");
        Serial.println(leerPosicion());
    }

    analogWrite(M1PWM, 0);
}

// --- HOMING ---
bool homingIzquierdo() {
    Serial.println("HOME iniciando...");
    // Si ambos sensores ya activos: abortar
    if (obstaculoIzq() && obstaculoDer()) {
        analogWrite(M1PWM, 0);
        Serial.println("HOMING abortado: ambos sensores activos.");
        return false;
    }

    // Si ya está activo el IZQ, no avances; pasa directo a despegue
    if (!obstaculoIzq()) {
        // Mover hacia el límite IZQ
        digitalWrite(M1DIR, HOMING_DIR_IZQ);
        while (!obstaculoIzq()) {
            // Si en el camino se activan ambos -> abortar
            if (obstaculoIzq() && obstaculoDer()) {
                analogWrite(M1PWM, 0);
                Serial.println("HOMING abortado: ambos sensores activos durante aproximación.");
                return false;
            }
            analogWrite(M1PWM, HOMING_PWM);
            delay(5);  // se mantiene hasta que el sensor IZQ se active
        }
        analogWrite(M1PWM, 0);
        Serial.print("HOMING:");
        Serial.println(leerPosicion());
    } else {
        Serial.println("HOMING: ya estaba en el límite IZQ.");
    }

    // Despegar
    if (obstaculoIzq()) {
        Serial.println("HOMING: ejecutando despegue");
        despegarDeLimite();
    }

    // Si tras el despegue ambos siguen activos -> fallo
    if (obstaculoIzq() && obstaculoDer()) {
        Serial.println("HOMING falló: ambos sensores activos tras despegue.");
        return false;
    }

    // Fijar CERO en la posición actual
    fijarPosicion(0);

    Serial.println("HOMING completado. Posición puesta a 0.");
    return true;
}

// --- Movimiento a posición ABSOLUTA ---
void moverMotor(long objetivo) {
    Serial.print("Objetivo ABS: "); Serial.println(objetivo);
    Serial.print("Posición actual antes de mover: "); Serial.println(leerPosicion());

    if (hayObstaculo()) {
        Serial.println("Límite presente antes de mover.");
        despegarDeLimite();
        if (hayObstaculo()) {
            Serial.println("Persisten obstáculos. No se moverá.");
            return;
        }
    }

    long pos = leerPosicion();
    if (objetivo > pos) { digitalWrite(M1DIR, HIGH); Serial.println("Motor ADELANTE..."); }
    else if (objetivo < pos) { digitalWrite(M1DIR, LOW); Serial.println("Motor ATRÁS..."); }
    else { Serial.println("Ya estamos en la posición deseada."); return; }

    while ((objetivo > leerPosicion() && digitalRead(M1DIR) == HIGH) ||
           (objetivo < leerPosicion() && digitalRead(M1DIR) == LOW)) {

        if (hayObstaculo()) {
            analogWrite(M1PWM, 0);
            Serial.print("Límite alcanzado en movimiento. Posición: ");
            Serial.println(leerPosicion());
            despegarDeLimite();
            return;
        }

        analogWrite(M1PWM, 255);
        Serial.print("Posición actual: ");
        Serial.println(leerPosicion());

        long p = leerPosicion();
        if ((digitalRead(M1DIR) == HIGH && p >= objetivo) ||
            (digitalRead(M1DIR) == LOW && p <= objetivo)) break;

        delay(10);
    }

    analogWrite(M1PWM, 0);
    Serial.print("Motor detenido en posición: ");
    Serial.println(leerPosicion());
}

// --- Movimiento RELATIVO---
void moverMotorIncremental(long delta) {
    Serial.print("Delta REL: "); Serial.println(delta);

    // Si hay límite, intenta despegar primero
    if (hayObstaculo()) {
        Serial.println("Límite presente antes del movimiento relativo.");
        despegarDeLimite();
        if (hayObstaculo()) {
            Serial.println("Persisten obstáculos. No se moverá.");
            return;
        }
    }

    // Relee posición tras posible despegue para que el objetivo sea coherente
    long posInicio = leerPosicion();
    long objetivo = posInicio + delta;
    Serial.print("Objetivo calculado (posInicio + delta): ");
    Serial.print(posInicio); Serial.print(" + "); Serial.print(delta);
    Serial.print(" = "); Serial.println(objetivo);

    moverMotor(objetivo);
}

void setup() {
    Serial.begin(115200);

    pinMode(M1DIR, OUTPUT);
    pinMode(M1PWM, OUTPUT);
    pinMode(ENCODER_A, INPUT);
    pinMode(ENCODER_B, INPUT);
    attachInterrupt(digitalPinToInterrupt(ENCODER_A), contarPulsos, RISING);

    pinMode(SENSOR_IZQ, INPUT);
    pinMode(SENSOR_DER, INPUT);

    Serial.println("Sistema listo.");
    Serial.println("Comandos:");
    Serial.println("  H          -> homing izquierdo");
    Serial.println("  <num>      -> movimiento RELATIVO de <num> ticks (p.ej. -600, 200)");
    Serial.println("  G <num>    -> ir a posición ABSOLUTA <num> ticks (p.ej. G 0, G 1500)");
    Serial.println("  C <mm>     -> movimiento RELATIVO por distancia en mm (p.ej. C 900 = +90cm, C -900 = -90cm)");
    Serial.println("Ingrese comando:");
}
void loop() {
    // Seguridad en loop
    if (hayObstaculo()) {
        analogWrite(M1PWM, 0);
        if (obstaculoIzq() && obstaculoDer()) {
            Serial.println("Ambos sensores activos en loop. Motor detenido.");
        } else {
            Serial.println("Límite detectado en loop. Ejecutando despegue.");
        }
    }

    // Comandos por Serial
    if (Serial.available()) {
        String comando = Serial.readStringUntil('\n');
        comando.trim();
        Serial.print("Comando recibido: "); Serial.println(comando);

        if (comando.equalsIgnoreCase("H")) {
            homingIzquierdo();

        } else if (comando.length() > 0 && (comando.charAt(0) == 'G' || comando.charAt(0) == 'g')) {
            // G <numero> -> posición ABSOLUTA (ticks)
            comando.remove(0, 1);
            comando.trim();
            long objetivoAbs = comando.toInt(); // acepta signos +/- (p.ej. G -1500)
            moverMotor(objetivoAbs);

        } else if (comando.length() > 0 && (comando.charAt(0) == 'C' || comando.charAt(0) == 'c')) {
            // C <mm> -> movimiento RELATIVO por distancia en milímetros
            comando.remove(0, 1);
            comando.trim();
            long mm = comando.toInt();           // acepta signo (p.ej. C -900)
            long deltaTicks = mmATicks(mm);      // mm -> ticks
            Serial.print("Movimiento relativo por distancia (mm): ");
            Serial.print(mm);
            Serial.print(" -> deltaTicks = ");
            Serial.println(deltaTicks);
            moverMotorIncremental(deltaTicks);

        } else {
            //número -> movimiento RELATIVO (delta en ticks)
            long delta = comando.toInt();        // acepta signo
            moverMotorIncremental(delta);
        }
    }
}
