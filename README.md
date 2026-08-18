# NACHI Rail Interface — ESP32

Sistema de integración entre un robot industrial NACHI y un riel motorizado controlado mediante ESP32.

El objetivo es permitir que el controlador NACHI envíe comandos discretos a una ESP32, que interpreta dichos comandos mediante una máquina de estados y controla el movimiento del riel a través de un puente H.

## Arquitectura

NACHI
  │
  ├── CMD_A
  ├── CMD_B
  └── STB
       │
       ▼
Interfaz eléctrica
       │
       ▼
     ESP32
       │
       ▼
Máquina de estados
       │
       ▼
   Puente H
       │
       ▼
 Motor del riel

## Comunicación NACHI → ESP32

La interfaz utiliza inicialmente tres señales digitales:

| CMD_A | CMD_B | STB | Acción |
|------:|------:|:---:|--------|
| 0 | 0 | ↑ | HOME |
| 0 | 1 | ↑ | MOVE P1 |
| 1 | 0 | ↑ | MOVE P2 |
| 1 | 1 | ↑ | MOVE P3 |

`CMD_A` y `CMD_B` seleccionan el comando.

`STB` indica a la ESP32 cuándo capturar y ejecutar el comando.

Las posiciones P1, P2 y P3 son objetivos configurables y no estados independientes de la máquina.

## Máquina de estados

La ESP32 utilizará los siguientes estados:

### INIT
Inicialización del sistema.

### IDLE
Sistema listo y esperando un comando.

### HOMING
Búsqueda de la referencia mecánica HOME.

Al finalizar correctamente:

    homed = true

### MOVING
Movimiento hacia el objetivo seleccionado:

    target = P1
    target = P2
    target = P3

### ERROR
Estado seguro ante una falla, STOP o condición inesperada.

Después de una falla:

    homed = false

Por lo tanto, deberá realizarse nuevamente HOME antes de aceptar movimientos que requieran una posición conocida.

## Hardware

### Sistema existente

- Robot industrial NACHI
- Controlador NACHI
- ESP32
- Puente H
- Motor DC del riel
- Fuente de alimentación

### Interfaz adicional

- Módulos de relé de 2 canales, 5 V, LOW trigger
- Convertidor DC-DC LM2596
- Caja auxiliar
- Bornera de 6 posiciones
- Cable multiconductor blindado de 4 vías, 22 AWG
- Prensaestopas
- Ferrules
- Tornillería

## I/O identificado en el NACHI

Durante la inspección del controlador se identificaron:

### Entradas digitales

    X0128 – X0135

### Salidas digitales

    Y0128 – Y0135

También se identificaron las referencias:

    P1
    M1
    I-COM

La integración se realizará desde las borneras disponibles, sin modificar directamente las tarjetas internas del controlador.

## Firmware

El firmware de la ESP32 se dividirá conceptualmente en:

    IO NACHI
        ↓
    Command Decoder
        ↓
    State Machine
        ↓
    Motion Control
        ↓
    H-Bridge
        ↓
    Rail Motor

La máquina de estados será independiente del destino solicitado.

Por ejemplo:

    MOVE P1
    MOVE P2
    MOVE P3

utilizan todos el estado `MOVING`; únicamente cambia el valor de `target`.

## Estado actual

- [x] Control del motor mediante ESP32
- [x] Puente H instalado
- [x] Motor del riel instalado
- [x] Identificación física del I/O del NACHI
- [x] Definición de arquitectura de comunicación
- [x] Definición inicial de comandos
- [x] Diseño conceptual de máquina de estados
- [x] Hardware de interfaz adquirido
- [ ] Montaje de caja auxiliar
- [ ] Ajuste y prueba del LM2596
- [ ] Validación de un canal NACHI → ESP32
- [ ] Validación de los tres canales
- [ ] Implementación del Command Decoder
- [ ] Implementación de la máquina de estados
- [ ] Integración con control del motor
- [ ] Pruebas HOME
- [ ] Pruebas P1 / P2 / P3
- [ ] Pruebas de ERROR y recuperación

## Próximo objetivo

Validar eléctricamente un único canal entre el NACHI y la interfaz.

Una vez validado:

1. Replicar el circuito para CMD_A, CMD_B y STB.
2. Verificar lectura desde la ESP32.
3. Implementar el decodificador de comandos.
4. Implementar la máquina de estados.
5. Integrar el control existente del motor.
6. Realizar pruebas progresivas de HOME y movimiento.

## Seguridad

- No conectar señales de 24 V directamente a GPIO de la ESP32.
- Verificar tensiones antes de conectar la electrónica.
- Realizar las primeras pruebas sin movimiento del riel.
- Validar individualmente cada canal antes de integrar el sistema completo.
- Mantener las funciones de seguridad originales del robot independientes de esta interfaz.

## Documentación

La documentación técnica del proyecto incluirá:

- Diagramas eléctricos
- Pinout definitivo
- Máquina de estados
- Tabla de comandos
- Fotografías de instalación
- Procedimiento de pruebas
- Resultados de validación
