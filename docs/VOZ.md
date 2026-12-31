# Llamadas de voz

Canales de voz de servidor y llamadas privadas de dos personas, con audio en los dos sentidos. Solo en Linux.

**Estado:** probado contra un servidor de voz local, con la biblioteca de cifrado de Discord y sonido sintético. **No se ha probado con Discord real.** No se da por verificado hasta que dos personas se oigan en un canal y en una llamada privada.

## Referencia

Yapfast en `e737dc7f25b36c34859d53de2b3e7563ae6c0cd8` (GPL-3.0). Los archivos portados están en los [avisos](../THIRD-PARTY-NOTICES.md). El protocolo se contrastó con la documentación de Discord sobre conexiones de voz y con el protocolo DAVE.

## Cómo va una llamada

| Paso | Dónde |
|---|---|
| Botones y estado que se ve | `src/ui/call.blood`, `src/app/calls.blood` |
| Gateway principal: op 4, sitios de voz, llamadas que suenan | `src/platform/gateway.blood`, `src/platform/session_calls.blood`, `src/core/seats.blood` |
| Sesión de voz: su propia tarea, con WebSocket, latido, reanudación y códigos de cierre | `src/platform/calls.blood`, `src/core/voice.blood` |
| Paquetes, orden, pérdidas y mezcla | `src/core/sound.blood`, `src/platform/calls.blood` |
| Bibliotecas nativas | `src/platform/voice_native.blood`, `src/platform/native/voice_*.c` |

**UDP y no WebRTC.** El servidor de voz de Discord ofrece a las aplicaciones de escritorio RTP cifrado sobre UDP, elegido con *Select Protocol*. Es lo que usa Yapfast. WebRTC es la vía de los navegadores y aquí solo añadiría ICE y DTLS sin necesidad.

| Biblioteca | Para qué | Por qué esta |
|---|---|---|
| libopus | Códec | Es la implementación de referencia de Opus |
| OpenSSL (libcrypto) | Transporte `aead_aes256_gcm_rtpsize` | La app ya la usaba |
| libsodium | Transporte `aead_xchacha20_poly1305_rtpsize` | El que Discord obliga a admitir; OpenSSL no lo trae |
| PulseAudio | Micrófono, altavoces y dispositivos | Funciona también con PipeWire y avisa cuando un dispositivo desaparece |
| libdave | Cifrado de extremo a extremo, obligatorio | Es la de Discord. Se abre al llamar; sin ella la llamada lo dice y no conecta |

No hay criptografía propia. TLS y sus comprobaciones no cambian.

## Reglas

- Mientras el cifrado de extremo a extremo no está listo, no se envía ni se reproduce nada. Yapfast es más permisivo en ese momento.
- El micrófono se abre al conectar, nunca antes de aceptar. Se cierra al silenciar, al ensordecer, si un moderador silencia, tras un error y al salir.
- Hacer clic en un canal de voz entra sin cambiar de página, y otro clic lo muestra, como en Yapfast. Entrar en otro canal con una llamada abierta pregunta antes. Aceptar una llamada entrante termina la que hubiera.
- Una caída se reanuda o se vuelve a conectar, con tres intentos. Un rechazo no se reintenta. Expulsión, canal borrado y sesión iniciada en otro sitio terminan la llamada con su motivo.
- Una llamada privada se cuelga sola tras tres minutos sin nadie más.
- Cerrar sesión, cambiar de cuenta y cerrar la app terminan la llamada.

## Limitaciones

- **Sin cancelación de eco, supresión de ruido ni control de ganancia.** Usa auriculares: con altavoces, la otra persona se oirá a sí misma. Los ajustes lo muestran desactivado con su motivo.
- Sin volumen por persona, medidor de nivel ni pulsar para hablar.
- El indicador de señal usa solo el tiempo de respuesta del servidor, no la pérdida de paquetes.
- Las llamadas de grupo no se ofrecen. No hay tonos, vídeo ni pantalla compartida.
- El TLS de Bloodycord solo habla la versión 1.3. No se sabe si todos los servidores de voz de Discord la aceptan. Si la llamada no pasa de «conectando», es lo primero que hay que mirar.
- El modo `aead_xchacha20_poly1305_rtpsize` tiene pruebas unitarias, pero no ha pasado por el servidor local.

## Preparar

```sh
sudo apt install libopus-dev libsodium-dev libpulse-dev cmake ninja-build g++ nlohmann-json3-dev
scripts/build.sh -o bloodycord
scripts/build-libdave.sh .
```

`build-libdave.sh` compila `libdave.so` desde una versión fija y la deja en la carpeta indicada. Tiene que estar junto al ejecutable, en `lib/` a su lado o en `../lib/bloodycord/`.

## Prueba manual

Discord no permite clientes no oficiales y el 31/12/2026 cerró una cuenta usada con Bloodycord. Usa solo una cuenta que puedas perder. Los dos con auriculares.

**Canal de servidor**

1. Entra con la otra persona en un servidor donde los dos podáis conectar y hablar.
2. Haz clic en el canal. Abajo debe poner «Voice connected» y «End-to-end encrypted».
3. Hablad por turnos y luego a la vez. El borde verde debe seguir a quien habla.
4. Silencia: la otra persona deja de oírte. Ensordece: dejas de oírla. Quita las dos cosas.
5. Cambia de canal de texto y abre un mensaje directo. El sonido debe seguir.
6. Cambia de micrófono y de salida en las flechas de la barra inferior.
7. Cuelga. El indicador de micrófono del sistema debe apagarse.

**Llamada privada**

1. Abre el mensaje directo y pulsa el teléfono. Cuelga antes de que responda y comprueba que a la otra persona le deja de sonar.
2. Llama otra vez, que acepte y hablad.
3. Que te llame. Antes de aceptar, el micrófono debe seguir apagado. Prueba a rechazar, a aceptar y a que cancele.
4. Cierra Bloodycord durante una llamada. La otra persona debe ver que sales.

Si algo falla, apunta el texto de la barra de voz y el momento. No hace falta ningún token ni registro.

## Pruebas sin Discord

- `blood test tests/voice_tests.blood tests/calls_tests.blood`: mensajes, cifrado de transporte, Opus, orden de paquetes y estado.
- `scripts/check-voice.sh [server|direct|moves|failures|devices]`: llamadas completas contra `tools/fake_voice.py`, con micrófonos y altavoces inventados en un PulseAudio propio. Comprueba por separado la señalización, el cifrado, la captura, el envío, la recepción y la reproducción, distinguiendo el tono de cada lado. No abre un micrófono real.
