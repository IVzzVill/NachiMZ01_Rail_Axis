Referencia de funciones y estado
================================

El sketch principal utiliza las funciones siguientes. Los valores y
comportamientos descritos corresponden al archivo guardado.

Encoder y posición
------------------

contarPulsos()
   Rutina IRAM_ATTR registrada al flanco ascendente de ENCODER_A. Suma o
   resta en posicionActual según el estado de ENCODER_B.

leerPosicion()
   Copia el contador compartido dentro de una sección protegida por
   noInterrupts() / interrupts().

fijarPosicion(long p)
   Asigna el contador del encoder de forma protegida.

distanciaDesdeCero()
   Devuelve el valor absoluto del contador. En el modo guardado se usa para
   información, no para cerrar el lazo de posición.

limiteIzq() y limiteDer()
   Devuelven verdadero si la entrada correspondiente está en LOW. Se
   muestran en imprimirEstado(); no detienen moverA().

Motor y órdenes
---------------

detenerMotor()
   Ejecuta analogWrite(M1PWM, 0).

moverManualAdelante() y moverManualAtras()
   Seleccionan M1DIR HIGH para F o LOW para B y aplican MOVE_PWM. Invalidan
   homed. El movimiento permanece activo hasta recibir S u otra acción que
   lo detenga; estas funciones no comprueban los límites.

hacerHome()
   Detiene el motor, pone contador y posicionTiempoMs a cero y marca
   homed=true. No busca una referencia física.

moverA(long objetivoMs)
   Comprueba homed y que el objetivo esté entre 0 y P3_MS. Calcula la
   duración según la diferencia con posicionTiempoMs y aplica PWM. Al
   recibir S por serial durante el movimiento, detiene y establece
   homed=false. Al finalizar registra el objetivo estimado.

moverAEncoder(long objetivo)
   Alternativa conservada dentro de un comentario de bloque. No se compila
   ni se llama. Incluye comparación con ticks y un timeout; su reactivación
   requiere adaptar las llamadas y verificar el comportamiento.

ejecutarComandoNachi()
   Lee A y B, invierte los niveles activos en LOW y calcula (a << 1) | b.
   Ejecuta HOME, P1, P2 o P3.

setup()
   Configura pines, interrupción, puerto serial y posición lógica inicial.
   La ESP32 asume que la posición física es cero.

loop()
   Detecta el flanco de activación de STB y recibe comandos seriales.
   Durante el bucle bloqueante de moverA no se supervisan nuevas órdenes
   NACHI, por lo que podrían perderse pulsos.

Variables principales
---------------------

* posicionTiempoMs: último objetivo temporizado estimado.
* posicionActual: contador del encoder, compartido con la interrupción.
* homed: bandera de referencia lógica, no una confirmación física.
* ultimoSTB: estado anterior de STB para detectar una nueva activación.
* MOVE_PWM: valor PWM; predeterminado en 180 en la versión guardada.

Comandos de diagnóstico serial
-------------------------------

* F / B: movimiento manual hacia regreso / hacia 100.
* S: detener. Durante moverA invalida la referencia lógica. Es un comando
  de software y no sustituye una parada independiente.
* Z / H: registrar cero lógico en la posición actual. H llama a hacerHome.
* T / STATUS: mostrar posición estimada, contador, referencia y sensores.
* P1 / P2 / P3: solicitar la posición temporizada correspondiente.
* V 180: ajustar PWM. La conversión actual usa String::toInt() y no verifica
  estrictamente que el texto sea numérico.

Limitaciones de integración
---------------------------

No hay señal de fin de movimiento, ocupado o falla de la ESP32 hacia el
NACHI. DELAY[1] en el NACHI no confirma la llegada. Una pérdida de
alimentación del motor o una parada externa pueden hacer que la posición
estimada deje de corresponder a la realidad sin que el firmware lo detecte.
El botón STOP del NACHI no se ha verificado como paro del riel.
