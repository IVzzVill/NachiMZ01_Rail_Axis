# Integración del riel externo con robot NACHI

## Descripción del proyecto

El proyecto busca integrar el **riel lineal externo del robot NACHI MZ07** con el controlador del robot, de manera que el movimiento del riel pueda ser solicitado directamente mediante las **entradas y salidas digitales (I/O) del NACHI**.

El sistema del riel ya cuenta con un **motor DC, puente H y ESP32**, por lo que esta nueva versión no pretende reemplazar el controlador existente. La modificación consiste en agregar una interfaz eléctrica que permita al NACHI enviar comandos al ESP32 de forma segura.

La arquitectura propuesta es:

**NACHI → I/O digital → relevadores optoaislados → ESP32 → puente H → motor del riel**

---

# Versión 1 — Sistema original

La primera versión fue desarrollada para comprobar el funcionamiento independiente del riel.

### Hardware

* ESP32.
* Puente H.
* Motor DC con reducción.
* Fuente de alimentación.
* Finales de carrera/sensores instalados en el riel.
* Botón de paro.
* Caja existente para la electrónica.

### Funcionamiento

El ESP32 controla directamente el puente H y, por medio de éste, el sentido de giro del motor.

De forma general:

**ESP32 → Puente H → Motor**

Esta versión permitió desarrollar y probar inicialmente:

* Movimiento hacia ambos sentidos.
* Control del motor desde el ESP32.
* Uso de los sensores del riel.
* Paro del movimiento.
* Lógica básica de control.

### Limitación de la V1

El sistema funciona de manera independiente al robot.

El **NACHI no puede solicitar directamente el movimiento del riel**, por lo que no existe todavía una coordinación automática:

**Robot ↔ Riel**

---

# Versión 2 — Integración con NACHI

La V2 mantiene el hardware funcional de la V1 y agrega una interfaz entre el controlador NACHI y el ESP32.

El objetivo es evitar modificar innecesariamente el sistema que ya funciona.

La arquitectura queda:

**Controlador NACHI**
↓
**Salidas digitales Y**
↓
**Módulo de relevadores optoaislados**
↓
**Entradas del ESP32**
↓
**Lógica de control existente**
↓
**Puente H**
↓
**Motor DC**
↓
**Riel lineal**

De esta forma, el NACHI únicamente solicita una acción y el ESP32 continúa siendo responsable del control físico del riel.

---

# Hardware agregado en V2

Para realizar la integración se dispone actualmente de:

* Módulo de relevadores de **2 canales, 5 V, LOW LEVEL TRIGGER y optoacopladores**.
* Convertidor DC-DC **LM2596**.
* Caja auxiliar ABS.
* Cable multiconductor de **4 vías, 22 AWG, con malla, Mylar e hilo dren**.
* Prensaestopas.
* Borneras.
* Cableado, férulas, conectores y tornillería.

También se adquirieron unidades adicionales del relevador y del LM2596 como repuesto.

La electrónica original del ESP32, puente H y motor permanece en su caja actual. La **caja auxiliar** será utilizada principalmente para alojar la interfaz correspondiente a la integración con el NACHI.

---

# I/O identificadas en el NACHI

Durante la inspección del controlador se identificó la tarjeta:

**NACHI UM378B**

También se localizaron las borneras correspondientes a señales de entrada y salida.

Entre las señales observadas se encuentran:

### Entradas

* X0128
* X0129
* X0130
* X0131
* X0132
* X0133
* X0134
* X0135

### Salidas

* Y0128
* Y0129
* Y0130
* Y0131
* Y0132
* Y0133
* Y0134
* Y0135

También se identificaron terminales etiquetadas como:

* **P1**
* **M1**
* **I-COM**

Desde el teach pendant también se verificó la existencia de los monitores de:

* **Input Signal Monitor**
* **Output Signal Monitor**

Esto permitirá comprobar posteriormente el cambio de estado de las señales durante las pruebas.

---

# Diferencias principales entre V1 y V2

| Característica             | V1           | V2                       |
| -------------------------- | ------------ | ------------------------ |
| Control del motor          | ESP32        | ESP32                    |
| Puente H                   | Sí           | Sí                       |
| Sensores del riel          | Sí           | Sí                       |
| Control independiente      | Sí           | Sí                       |
| Comunicación con NACHI     | No           | Sí                       |
| Uso de I/O del robot       | No           | Sí                       |
| Aislamiento entre sistemas | No requerido | Relevadores optoaislados |
| Caja auxiliar              | No           | Sí                       |
| Coordinación robot-riel    | No           | Objetivo principal       |

La diferencia fundamental es que **la V2 no reemplaza el controlador del riel desarrollado en la V1**.

La V2 agrega una capa superior de control:

**V1:**
`ESP32 → movimiento`

**V2:**
`NACHI → orden → ESP32 → movimiento`

---

# Trabajo actual

Actualmente **todavía no se ha realizado la conexión eléctrica entre el NACHI y la nueva interfaz**.

Antes de conectar cualquier señal se está caracterizando eléctricamente el I/O del controlador para evitar asumir incorrectamente cómo trabajan sus entradas y salidas.

Las primeras mediciones planeadas son:

1. Medir el voltaje entre **P1 y M1**.
2. Medir **X0128 respecto a M1**.
3. Medir **Y0128 respecto a M1**.
4. Activar una salida desde el NACHI y observar eléctricamente su comportamiento.
5. Confirmar si las señales trabajan suministrando +24 V o conmutando hacia 0 V.

Una vez confirmado esto se determinará la conexión definitiva hacia el módulo de relevadores.

---

# Objetivo inmediato

El siguiente objetivo es realizar una prueba mínima y segura:

**NACHI → una salida digital → un canal del relevador**

Primero se verificará únicamente que:

1. El NACHI pueda cambiar el estado de una salida.
2. La señal pueda activar correctamente el relevador.
3. La activación pueda detectarse posteriormente desde el ESP32.

En esta etapa **no es necesario mover el motor**.

Una vez validada esta comunicación se conectará el ESP32 y posteriormente se habilitará el movimiento del riel.

---

# Objetivo final

La meta es que un programa del robot pueda solicitar movimientos del riel como parte de una secuencia automática.

Conceptualmente:

**Programa NACHI** ->
**Activa salida digital** ->
**Interfaz optoaislada** ->
**ESP32 detecta comando**->
**ESP32 ejecuta movimiento**
->
**Sensor confirma posición**
->
**Sistema continúa secuencia**

Posteriormente se puede implementar comunicación en ambos sentidos, de manera que el ESP32 no sólo reciba comandos del NACHI, sino que también pueda enviar señales de estado como:

* Riel en posición.
* Movimiento terminado.
* Límite alcanzado.
* Sistema listo.
* Error o condición de seguridad.

El objetivo final es convertir el riel desarrollado originalmente como un sistema independiente en un **subsistema integrado al robot NACHI**, conservando el control existente del ESP32 y utilizando las I/O industriales del robot como interfaz entre ambos sistemas.
