Arquitectura y señales
======================

Flujo de la orden
-----------------

.. code-block:: text

   NACHI            Optoacoplador         ESP32          Driver       Motor
   101 / Y0132 ---> I1 → O1 -----------> GPIO 25 (A)
   102 / Y0133 ---> I2 → O2 -----------> GPIO 32 (B)
   103 / Y0134 ---> I3 → O3 -----------> GPIO 33 (STB)
                                          GPIO 5 (PWM) --> M1PWM
                                          GPIO 18 (DIR) --> M1DIR

El lado de entrada del optoacoplador y sus retornos deben verificarse según
el esquema y el cableado de la instalación. No se ha confirmado que I-COM
sea el común de las salidas Y; no deducir la polaridad por el nombre.

Asignación en el código guardado
--------------------------------

.. list-table::
   :header-rows: 1
   :widths: 25 25 50

   * - Identificador
     - GPIO
     - Función
   * - CMD_A_PIN
     - 25
     - Salida lógica NACHI 101, física Y0132.
   * - CMD_B_PIN
     - 32
     - Salida lógica NACHI 102, física Y0133.
   * - STB_PIN
     - 33
     - Disparo NACHI 103, física Y0134.
   * - M1PWM
     - 5
     - PWM del canal 1 del driver.
   * - M1DIR
     - 18
     - Dirección del canal 1.
   * - ENCODER_A / B
     - 34 / 35
     - Encoder; no controla la posición en el modo actual.
   * - SENSOR_IZQ / DER
     - 26 / 27
     - Sensores consultados en estado; no paran el modo actual.

Protocolo de comandos
---------------------

La tarjeta de optoacoplamiento proporciona lógica activa en bajo. Los pines
usan INPUT_PULLUP: lectura cruda 1 es inactivo y 0 es activo. El firmware
convierte esa lectura a bits lógicos antes de decodificar A y B.

.. list-table::
   :header-rows: 1
   :widths: 15 15 70

   * - A lógico
     - B lógico
     - Orden al activar STB
   * - 0
     - 0
     - HOME lógico.
   * - 0
     - 1
     - P1.
   * - 1
     - 0
     - P2.
   * - 1
     - 1
     - P3.

Primero se fijan A y B y después se activa STB. Para una orden nueva, STB
debe regresar a inactivo. En el arranque ultimoSTB inicia en true, por lo
que primero debe observarse STB inactivo antes de aceptar un flanco.
El código no envía una señal de confirmación o llegada al NACHI.

HOME
----

hacerHome() detiene la salida PWM y registra la posición actual como cero.
**No desplaza el riel al cero físico**. Al encender o reiniciar, el código
también asume que el riel ya se encuentra físicamente en cero.
