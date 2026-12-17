# CRT Drum TV (prototipo)

El Wiimote es la baqueta y el sonido sale por las bocinas de la tele.
No necesitas amplificador ni tocar la pantalla. Usa la correa del Wiimote.

| Cómo | Suena |
|---|---|
| Golpe con el Wiimote | caja |
| Golpe manteniendo B | bombo |
| Golpe manteniendo A | platillo |
| Golpe manteniendo A + B | tom |
| Golpe con el Nunchuk (opcional) | bombo |
| Golpe con Nunchuk manteniendo Z | tom |
| 1 | encender / apagar la base cyberpunk (110 bpm) |
| + / − | más / menos sensible |
| HOME o RESET | salir |

Columnas en pantalla, de izquierda a derecha: bombo, caja, platillo, tom.

## Compilar
`make` con devkitPro (grupo `wii-dev`), o sube la carpeta (con `.github`) a un
repositorio de GitHub y descarga el resultado desde la pestaña Actions.
Copia `boot.dol` y `meta.xml` a `SD:/apps/crtdrumtv/`.
