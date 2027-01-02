# Llamadas de voz

Canales de voz de servidor y llamadas privadas de dos personas, con audio en los dos sentidos. En Linux, y sin probar con una ventana real en [Windows y macOS](#windows-y-macos).

**Estado:** en una llamada privada real dos personas se oyeron, con sonido mejorable y con el borde verde siempre en quien llamaba. Lo que se corrigió después solo está probado contra un servidor de voz local, con la biblioteca de cifrado de Discord y sonido sintético. Falta repetir la llamada real y probar un canal de servidor.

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
| speexdsp | Eco, ruido y ganancia del micrófono | Está en todas las distribuciones, es pequeña y en C. WebRTC quita mejor el eco, pero no hay un paquete común |
| PulseAudio | Micrófono, altavoces y dispositivos | Funciona también con PipeWire y avisa cuando un dispositivo desaparece |
| libdave | Cifrado de extremo a extremo, obligatorio | Es la de Discord. Se abre al llamar; sin ella la llamada lo dice y no conecta |

No hay criptografía propia. TLS y sus comprobaciones no cambian.

## Para que no se corte

- **Cada reloj manda en lo suyo.** El micrófono, los altavoces y la red no van exactamente igual. Los altavoces piden lo que les falta (`Audio.room`) y el micrófono se lee entero en cada vuelta. Antes se escribía y se leía un bloque por vuelta, y con PipeWire aparecía algún hueco.
- **La espera se adapta a la red** (`Queue`, en `src/core/sound.blood`): 40 ms si llega puntual y hasta 220 ms si llega a golpes. Cuando sobra, dos paquetes se funden en uno con un cruce de 5 ms, sin salto.
- **La puerta del micrófono aprende cómo es la habitación** (`Gate`). Mide el ruido de fondo y cuánto vuelve de los altavoces, y solo se abre por encima de los dos. Con el umbral fijo de antes, un ventilador o la voz del otro la mantenían abierta, y el borde verde marcaba siempre a quien tenía altavoces.
- El borde verde propio se apaga 240 ms después de la última palabra. El de los demás sale de lo que suena, no de lo que anuncian.

Los sonidos propios (silenciar, ensordecer, entrar, salir y los dos tonos de llamada) se generan con números en `src/core/chimes.blood` y suenan por su cuenta en `src/platform/bell.blood`. No hay archivos ni grabaciones de nadie.

## Reglas

- Mientras el cifrado de extremo a extremo no está listo, no se envía ni se reproduce nada. Yapfast es más permisivo en ese momento.
- El micrófono se abre al conectar, nunca antes de aceptar. Se cierra al silenciar, al ensordecer, si un moderador silencia, tras un error y al salir.
- Hacer clic en un canal de voz entra sin cambiar de página, y otro clic lo muestra, como en Yapfast. Entrar en otro canal con una llamada abierta pregunta antes. Aceptar una llamada entrante termina la que hubiera.
- Una caída se reanuda o se vuelve a conectar, con tres intentos. Un rechazo no se reintenta. Expulsión, canal borrado y sesión iniciada en otro sitio terminan la llamada con su motivo.
- Una llamada privada se cuelga sola tras tres minutos sin nadie más.
- Cerrar sesión, cambiar de cuenta y cerrar la app terminan la llamada.

## Windows y macOS

La lógica es la misma. Cambian las bibliotecas del sistema:

| Parte | Linux | Windows | macOS |
|---|---|---|---|
| Micrófono y altavoces | PulseAudio o PipeWire | WASAPI, con miniaudio | Core Audio, con miniaudio |
| AES-256-GCM | OpenSSL | libsodium, si el procesador tiene las instrucciones; si no, XChaCha20 | Igual que en Windows |
| Clave del inicio de sesión | OpenSSL | CNG | Security |
| Token guardado | `secret-tool` | Administrador de credenciales | Llavero |
| libdave | `scripts/build-libdave.sh` | La compilación oficial de Discord, con su hash fijado | Igual que en Windows |

**Comprobado en las máquinas de GitHub**, sin ventana, sin cuenta y sin Discord: la app compila, pasan todas las pruebas y `tools/native_check.c` comprueba el códec, los dos cifrados, la clave del inicio de sesión y que libdave abre y crea su paquete de claves. En macOS, además, abre los altavoces y el micrófono y comprueba su ritmo. En Windows, además, guarda, lee y borra un token inventado; esas máquinas no tienen tarjeta de sonido.

**Sin comprobar:** la ventana, entrar en Discord, una llamada completa y, en macOS, el llavero. El audio con miniaudio hizo una llamada completa contra el servidor local, pero en Linux.

En macOS, el sistema pide permiso para el micrófono al programa desde el que se abre Bloodycord, por ejemplo la terminal.

## Limitaciones

- **Con altavoces, el eco se quita solo en parte.** Mientras no hablas no sale nada, pero si habláis a la vez la otra persona puede oírse un poco. Con auriculares no pasa.
- Sin volumen por persona, medidor de nivel ni pulsar para hablar.
- El indicador de señal usa solo el tiempo de respuesta del servidor, no la pérdida de paquetes.
- Las llamadas de grupo no se ofrecen. No hay vídeo ni pantalla compartida.
- El TLS de Bloodycord solo habla la versión 1.3. No se sabe si todos los servidores de voz de Discord la aceptan. Si la llamada no pasa de «conectando», es lo primero que hay que mirar.
- El modo `aead_xchacha20_poly1305_rtpsize` tiene pruebas unitarias, pero no ha pasado por el servidor local.

## Preparar

```sh
sudo apt install libopus-dev libsodium-dev libspeexdsp-dev libpulse-dev cmake ninja-build g++ nlohmann-json3-dev
scripts/build.sh -o bloodycord
scripts/build-libdave.sh .
```

`build-libdave.sh` compila `libdave.so` desde una versión fija y la deja en la carpeta indicada. Tiene que estar junto al ejecutable, en `lib/` a su lado o en `../lib/bloodycord/`.

## Prueba manual

Discord no permite clientes no oficiales con cuentas de usuario y puede cerrar la cuenta. Usa solo una que no te importe perder. Los dos con auriculares.

**Canal de servidor**

1. Entra con la otra persona en un servidor donde los dos podáis conectar y hablar.
2. Haz clic en el canal. Abajo debe poner «Voice connected» y «End-to-end encrypted».
3. Hablad por turnos y luego a la vez. El borde verde debe seguir a quien habla. Repetidlo una vez sin auriculares.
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
- `scripts/check-voice.sh [smooth|busy|network|home|sounds|server|direct|moves|failures|devices]`: llamadas completas contra `tools/fake_voice.py`, con micrófonos y altavoces inventados en un PulseAudio propio. Comprueba por separado la señalización, el cifrado, la captura, el envío, la recepción y la reproducción, distinguiendo el tono de cada lado. No abre un micrófono real. `smooth`, `busy` y `network` cuentan los cortes de un tono continuo; `home` simula una habitación con ventilador y altavoces; `CHECK_SOUND=pipewire` usa PipeWire en vez de PulseAudio.
