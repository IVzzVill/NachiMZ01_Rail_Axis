Pruebas, archivos y compilación
===============================

Archivos del proyecto
---------------------

.. list-table::
   :header-rows: 1
   :widths: 55 45

   * - Archivo relativo a la carpeta del proyecto
     - Uso
   * - Pruebas/Nachi/NachiRail/NachiRail.ino
     - Firmware integrado documentado.
   * - Pruebas/Relees/Relees.ino
     - Diagnóstico de A, B y STB; no manda movimiento.
   * - Pruebas/Motor/MotorTest/MotorTest.ino
     - Prueba individual del motor.
   * - Pruebas/Calibracion/CalibracionRiel/CalibracionRiel.ino
     - Prueba de movimiento y encoder.
   * - THERIEL/THERIEL.ino
     - Código anterior con encoder y homing.

La lista de avances del README es conceptual y puede no reflejar las pruebas
posteriores.

Arduino IDE
-----------

1. Abrir el archivo .ino correspondiente.
2. Seleccionar ESP32 Dev Module y el puerto de la placa; durante las pruebas
   se utilizó COM3, aunque el puerto puede cambiar.
3. Compilar y cargar solo cuando el sistema esté preparado. Un reinicio
   hace que el código integrado asuma la posición física actual como cero.
4. Para diagnóstico serial, seleccionar 115200 baudios y final de línea
   New Line.

Comprobación de señales
-----------------------

Relees.ino imprime lecturas A, B y STB de manera periódica. Para P1, con A
inactivo, B activo y STB activo, se espera raw A=1, B=0, STB=0 y
STB activo -> P1. La aplicación integrada, en cambio, procesa la transición
de STB y no imprime continuamente esas tres lecturas.

Si el LED rojo de entrada del opto enciende pero el GPIO no cambia,
comprobar por separado su alimentación y salida, sus conexiones y el GND
de la ESP32. Nunca aplicar directamente la tensión industrial a un GPIO.
Verificar alimentación de salida y niveles compatibles con 3,3 V. Los
retornos y la polaridad del lado NACHI deben verificarse en su esquema.

Sphinx: generar el sitio local
------------------------------

Desde PowerShell, situarse en Documentacion_Sphinx y ejecutar:

.. code-block:: powershell

   python -m pip install sphinx
   python -m sphinx -b html -W . _build/html

Abrir _build/html/index.html en el navegador. El proyecto es documentación
Sphinx estándar en archivos reStructuredText; codigo.rst incluye los
archivos fuente existentes.

Fuentes
-------

* NachiRail.ino, Relees.ino y archivos de prueba de la carpeta.
* Manual NACHI 22281-0099-1637543894356.pdf: enseñanza de funciones,
  comprobación de pasos y selección de funciones.
* Manual de señales 26194090.pdf.
* Información y pruebas comunicadas durante el desarrollo del proyecto.
