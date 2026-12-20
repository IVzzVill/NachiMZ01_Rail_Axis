Modos de control y bloques comentados
=====================================

Resumen
-------

.. list-table::
   :header-rows: 1
   :widths: 25 40 35

   * - Elemento
     - Estado en el archivo guardado
     - Para qué se usa
   * - PWM MOVE_PWM
     - Activo en movimiento temporizado y manual.
     - Mando del motor; no es una posición.
   * - Posición por tiempo moverA
     - Activo.
     - Calcula duración y dirección desde una posición estimada.
   * - Posición por encoder moverAEncoder
     - Comentado dentro de un bloque de comentario.
     - Alternativa conservada, no conectada al flujo actual.

En C/C++, el código **comentado no se ejecuta**. Se deja activo únicamente
el método seleccionado y se mantiene comentado el alternativo. No hay un
selector de modo listo en esta versión.

Modo guardado: posición por tiempo con PWM
------------------------------------------

El archivo usa moverA(long objetivoMs). P1_MS, P2_MS y P3_MS están en
milisegundos; posicionTiempoMs guarda el último objetivo estimado y MOVE_PWM
determina el PWM. Se calcula la diferencia entre el nuevo objetivo y el
estimado, se fija la dirección y se aplica PWM por esa duración.

.. code-block:: cpp

   // Fragmento representativo de la versión guardada.
   const long P1_MS = 5000;
   const long P2_MS = 10000;
   const long P3_MS = 15000;
   uint8_t MOVE_PWM = 180;

ejecutarComandoNachi() y el procesamiento serial llaman a moverA con las
constantes P1_MS, P2_MS y P3_MS. El comando V cambia MOVE_PWM en memoria
hasta reiniciar; hacerlo puede cambiar la distancia recorrida para una misma
duración.

Los límites por encoder no están activos en este modo. Las entradas de los
sensores se muestran en STATUS, pero no detienen el movimiento automático
ni manual. Una posición estimada no confirma que el motor haya girado o que
el riel haya llegado.

Bloque alternativo: encoder
---------------------------

El código alternativo empieza y termina así:

.. code-block:: cpp

   /* Control por encoder conservado para retomarlo cuando se repare.
   bool moverAEncoder(long objetivo) {
       // ... implementación existente ...
   }
   */

Se conservan además P1_TICKS, P2_TICKS, P3_TICKS, RAIL_MIN_TICKS y
RAIL_MAX_TICKS. Aunque contarPulsos() y la interrupción están configuradas,
el bloque anterior no se ejecuta por estar comentado y ninguna orden de
posición lo llama.

.. important::

   Quitar solo los delimitadores del comentario no cambia el modo: las
   llamadas activas seguirían usando moverA con valores en milisegundos.
   Para volver al encoder hay que revisar las llamadas NACHI y serial, usar
   objetivos en ticks, resolver nombres y unidades, validar sentido y
   calibración y comprobar el comportamiento. El bloque alternativo no es
   un selector automático ni se ha validado como función de seguridad.

Procedimiento de cambio para el programador
--------------------------------------------

1. Guardar una copia de la versión operativa y registrar el firmware
   efectivamente cargado en la ESP32.
2. Identificar el algoritmo de posición deseado: tiempo estimado o encoder.
   PWM es el mando del motor y se puede usar con cualquiera de los dos.
3. Mantener activo el bloque elegido y comentar el otro. Si se cambia a
   encoder, actualizar explícitamente todas las llamadas y las unidades de
   los objetivos. No enviar constantes en milisegundos a una función que
   espera ticks.
4. Revisar el tratamiento de HOME, posición desconocida, parada y reinicio.
5. Compilar el sketch y ensayar con el sistema asegurado y supervisión
   competente. Verificar dirección, límites físicos, lectura del encoder y
   respuesta ante fallos antes de integrarlo con movimientos del robot.

La última prueba reportada con el encoder indicaba raw=0 aun con el motor
en movimiento. Es necesario resolver y validar esa lectura antes de
utilizarla para posicionar.
