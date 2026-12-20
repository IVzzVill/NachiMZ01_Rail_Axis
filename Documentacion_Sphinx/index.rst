Documentación del código: NACHI Rail
====================================

La interfaz recibe órdenes digitales del controlador NACHI y acciona el
motor del riel mediante una ESP32 y un puente H.

.. important::

   Se documenta el archivo guardado Pruebas/Nachi/NachiRail/NachiRail.ino,
   revisado el 20 de diciembre de 2026. El usuario indicó que realizó otra
   modificación relacionada con PWM, pero esa versión no se encontraba en
   la carpeta revisada. No se debe asumir que esta versión coincida con lo
   cargado en la ESP32.

.. toctree::
   :maxdepth: 2
   :caption: Contenido

   arquitectura
   modos
   referencia
   pruebas
   codigo

El control de potencia del motor utiliza PWM. La versión guardada calcula
las posiciones por **tiempo**, mientras que la función por **encoder** se
encuentra comentada. El PWM no mide la posición.
