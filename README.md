# ND-07 // MONOLITH · FM-1 · v1.9.9.8

Firmware para el **M-VAVE FM-1**: un sampler y sintetizador para diseñar efectos de sonido de videojuegos. Es la
versión de bolsillo de la estación ND-07 // MONOLITH para REAPER, escrita en C entero para el chip JieLi AC79 (sin FPU).

19 páginas en el orden del trabajo: escoges el **ENGINE** (el motor de siempre o el chip de una consola: YM2149, YM2612,
SPC700, SCSP, DMG y 2A03, con su propia aritmética y acordes en los que tienen canales), un **ASSET** de partida o uno
de tus 8 **USER**, armas la fuente (osciladores, samples, granos),
le das forma, color y espacio, la mueves como la movería el juego (LFOs), la varías y la entregas (**VARIATION**, **PHYSICS**, **BATCH**).
Además: HAPPY ACCIDENT, locks de parámetros, 16 pasos de UNDO, FACTORY RESET y 5 temas (EVA-01 por defecto).

Construido sobre [Dinghy](https://github.com/zvenson/dinghy) (zvenson): USB, MIDI, actualizaciones, rescate USB,
pantalla y flash. Licencia GPL-3.0-only.

> **Estado: 1.9.9.8.** Corre en el FM-1; cada versión se prueba en el simulador de host (audio y capturas) y se compila
> en GitHub Actions con la toolchain de JieLi. Las sesiones de la 1.1 en adelante se cargan.

## Lo que tienes que saber

1. **Instalar es bajo tu riesgo.** Mantén **OCT−** al encender y entras al rescate USB; el
   [FM-1 Firmware Hub](https://thefirmwarehub.com) te regresa al firmware oficial. Ver [Instalar y actualizar](#instalar-y-actualizar).
2. **ND-07 puede sobrescribir lo que otro firmware personalizado guardó en la flash** (sesiones, samples): instálalo sobre el oficial.
3. **Al encender estás en 01 ENGINE.** Botones de grupo: **un toque** = siguiente juego de perillas (A→B→C→D→A); **dos toques rápidos** (< 300 ms) = siguiente módulo del botón. Ver [El flujo de trabajo](#el-flujo-de-trabajo).
4. **SEL sostenido** = el segundo trabajo de cada control (lock, UNDO, tema...). **Un toque de SEL** = la acción de la página; el pie de pantalla la dice. Ver [Panel](#panel).
5. **SAVE** guarda la sesión; en **02 ASSETS C** guarda el patch en el USER que elijas. Ver [Panel](#panel).
6. **Inicio limpio:** los valores de fábrica son secos (sin filtro, OTT, delay ni reverb). **SEL + OCT−** dos veces (antes de 1 s) = CLEAN ALL, todo a su valor de fábrica (un **UNDO** lo regresa). **FACTORY RESET** = encender con SEL sostenido 2 s; tus USER y tus samples se quedan. Ver [Panel](#panel).
7. **SNES (SPC700) y Saturn (SCSP) no tienen osciladores:** tocan el SAMPLE de 03 a la tecla de cada nota, y **LOOP** en 03 C decide si la nota se sostiene. Si el SAMPLE es PUNCH (o el del otro chip), arrancan con VOX AH (SPC700) o BELL (SCSP). Ver [El flujo de trabajo](#el-flujo-de-trabajo).
8. **8 USER** en 02 ASSETS C, y el respaldo de la sesión y los USER en la página web (archivo `.nd07`). Ver [La página web](#la-página-web-chaos-pad-samples-y-respaldo).
9. **Una voz, sin entrada de audio.** YM2149, DMG y 2A03 tocan acordes con las teclas que sostienes; el resto suena una nota a la vez. Grabar = re-samplear la salida del FM-1, o subir un archivo por la página web. Ver [Límites](#límites-de-esta-versión).
10. **Dos páginas escondidas** (RTPC y CHAOS PAD): **SEL + LFO**. Ver [Páginas escondidas](#páginas-escondidas).

## Instalar y actualizar

**Lo más sencillo: la página del instalador** (Chrome o Edge, sin instalar nada):
`https://richcer87.github.io/ND07-MONOLITH-FM-1/install.html`

1. Conecta el FM-1 por USB y presiona **Conectar FM-1**.
2. La página ya trae **la última compilación de `main`**. También puedes arrastrar cualquier `.fwsc` de ND-07.
3. Presiona **Instalar**. Tarda alrededor de un minuto y el FM-1 se reinicia solo. Si algo se corta, vuelve a conectar
   y presiona Instalar otra vez: termina la escritura que quedó a medias.

**En Windows, con doble clic:** `tools/ND07-Update.cmd` (junto a `tools/fm1_install.py`). Descarga la última
compilación y la instala; si arrastras un `.fwsc` encima, instala ese. Necesita Python 3 (instala `mido` y
`python-rtmidi` la primera vez). A mano: `py tools\fm1_install.py nd07.fwsc`.

**Emulador:** [joakimeriksson.github.io/fm1-emu](https://joakimeriksson.github.io/fm1-emu/) abre un `.fwsc` sin el
aparato.

**FM-1 Firmware Hub:** sirve para volver al firmware oficial y para publicar ND-07 para otros. Cómo se publica y se
actualiza está en [docs/DESARROLLO.md](docs/DESARROLLO.md).

## El flujo de trabajo

Cada botón de grupo (HOME, ENV, EDIT, GLO, FX, SEQ, LFO, ARP) es un paso. Un toque pasa al siguiente juego de perillas del
módulo (A → B → C → D → A, sin salir del módulo). Dos toques seguidos, en menos de 300 ms, pasan al siguiente módulo de
ese botón, empezando en A; un módulo con un solo juego de perillas pasa al siguiente con un toque. Un botón de otro grupo
va al primer módulo de ese grupo, en A. **SELECT** recorre las 19 páginas. Al encender estás en **01 ENGINE**: primero
escoges con qué se hace el sonido, luego el asset o el synth. SPC700 y SCSP no tienen osciladores: tocan el SAMPLE de 03 a
la tecla de cada nota, y LOOP en 03 C (SUSTAIN) decide si la nota se sostiene.

| Paso | Botón | Páginas |
| --- | --- | --- |
| Motor, punto de partida y fuente | **HOME** | 01 ENGINE · 02 ASSETS · 03 OSC & SAMPLE |
| Material | **ARP** | 04 GRAIN ENGINE · 05 SAMPLE LAB |
| Dar forma | **ENV** | 06 ENVELOPES (D: TRANSIENT) |
| Color | **EDIT** | 07 RESONATOR · 08 DESTROY · 09 3-BAND EQ · 10 RES MOD FILTER |
| Pegar | **GLO** | 11 OTT MULTIBAND |
| Colocar | **FX** | 12 DELAY + FLANGER · 13 MULTIBAND REVERB (C: SPACE) |
| Mover (lo que controla el juego) | **LFO** | 14 LFO 1 + 2 |
| Variar y entregar | **SEQ** | 15 VARIATION + MORPH · 16 PHYSICS TRIGGER · 17 BATCH + FIRE TEST |

| # | Página | Perillas A | Perillas B (C, D) |
| --- | --- | --- | --- |
| 01 | **ENGINE** | ENGINE y las tres primeras del motor | B: las otras cuatro del motor · C: PRINT, RATE, GRIT · D (los macros): MACRO, STEP, el valor, LENGTH (con ND07 solo A y los macros, como B) |
| 02 | **ASSETS** | ASSET, VARY, HA KIND, OUT | B: PRESET (SEL: un NEW SFX de ese tipo con el motor) · C: USER (8 patches tuyos: SAVE guarda, SEL carga) |
| 03 | OSC & SAMPLE | SOURCE, WAVE (15 ondas), SAMPLE, BLEND | B: TUNE, COLOR, STRETCH, REC · C: LOOP, L POS, L LEN, XFADE · D: VOICES, L PITCH, DETUNE, L LEVEL |
| 04 | GRAIN ENGINE | POS, SIZE, DENS, SPRAY | REVERSE, GRAIN, FREEZE, RND PIT |
| 05 | SAMPLE LAB | TOOL, AMOUNT | — |
| 06 | ENVELOPES | ATTACK, DECAY, SUSTAIN, RELEASE | B: GLIDE, VELO, PITCH, OUT · C: M ATK, M DEC, M AMT, M TGT · D (TRANSIENT): ATTACK, SUSTAIN, TIME, OUT |
| 07 | RESONATOR | BODY, PITCH, DECAY, RES MIX | DAMP, SPREAD, HIT POS, KEY TRK |
| 08 | DESTROY | DRIVE, SHAPE, BITS, RATE | RING HZ, RING MIX, TONE, MIX |
| 09 | **3-BAND EQ** | LOW, MID, HIGH (±15 dB), MID HZ | LOW HZ, HIGH HZ, MID Q, OUT |
| 10 | RES MOD FILTER | FREQ, RES, MODE, SLOPE | DEPTH, RATE, MOD SRC, ANALOG |
| 11 | OTT MULTIBAND | A: DEPTH, TIME, UP, DOWN · B: IN, OUT, STYLE, PLACE | C: LOW, MID, HIGH, THRESH · D: X-LO, X-HI, SOLO |
| 12 | DELAY + FLANGER | TIME, FDBK, DLY MIX, ROUTE | RATE, DEPTH, REGEN, FLG MIX |
| 13 | MULTIBAND REVERB | SIZE, DECAY, PRE-DLY, REV MIX | B: LOW x, HIGH x, X-LO, X-HI · C (SPACE): DIST, OCCLUDE, PASS-BY, DOPPLER |
| 14 | LFO 1 + 2 | SHAPE, RATE, MIX, TARGET (LFO 1) | SHAPE, RATE, MIX, TARGET (LFO 2) |
| 15 | VARIATION + MORPH | VARY, SEED, KEYS, RESEED | MORPH, HA AMT, EVOLVE, HA KIND |
| 16 | PHYSICS TRIGGER | TRIGGER, HITS, TIME, FALL | PITCH, JITTER |
| 17 | BATCH + FIRE TEST | BATCH, COUNT, SPACE, GATE | B: RATE, POOL, ORDER · C: MATCH, TARGET |

La cadena de audio (mono): ENGINE (la fuente de 03 o un chip) × ENV → RESONATOR → TRANSIENT → DESTROY → EQ → FILTER →
OTT (PRE) → DELAY + FLANGER → REVERB → OTT (POST) → PRINT → SPACE → limitador → salida.

Lo que hace cada motor, las páginas 02 ASSETS B y C y lo que dibuja cada pantalla: [docs/MODULOS.md](docs/MODULOS.md).

## Panel

Una sola regla: **cada control solo hace su trabajo; con SEL sostenido hace su segundo trabajo, el mismo en todas las
páginas**. Un toque de SEL es la acción de la página (el pie de pantalla dice cuál). Si sostienes SEL sin tocar nada,
el pie muestra los segundos trabajos uno tras otro, y al soltar no pasa nada.

| Control | Solo | Con SEL sostenido |
| --- | --- | --- |
| Botones de grupo | su paso del trabajo; un toque: el siguiente juego de perillas (A→B→C→D→A); dos toques seguidos (< 300 ms): el siguiente módulo del botón | (lo mismo) |
| **SELECT** | página anterior / siguiente (las 19) | juego de perillas A B C D de la página |
| **K1..K4** | los parámetros de la página | lock / unlock de ese parámetro |
| **ALGORITHM** | onda del oscilador | tema (EVA-01, 01 TEST, 02 PROD…) |
| **PRESETS** | slot de sample | asset anterior / siguiente: se carga y suena (desde cualquier página) |
| **PLAY** | un C4 sostenido | **STOP ALL**: detiene BATCH, FIRE TEST, PHYSICS, el barrido RTPC y toda nota |
| **REC** | ☢ HAPPY ACCIDENT (en la familia de HA KIND) | **UNDO** |
| **SAVE** | guardar sesión (con A y B, y el sample grabado); en **02 ASSETS C**, guardar el patch en el USER elegido | borrar todos los locks |
| **OCT− / OCT+** | octava | **RESET** / **RANDOMIZE** el módulo de la página (en ASSETS: un asset al azar). **OCT−** otra vez antes de 1 s: **CLEAN ALL**, todos los parámetros de todas las páginas a su valor de fábrica, con lock o sin él; el slot de sample, el tema, los locks y A / B se quedan, y un **UNDO** lo regresa todo |
| Teclas **F3..G5** | tocar (sostener = nota sostenida, monofónico, última nota gana, glide legato) | |
| **SEL (toque)** | la acción de la página: **01** A: cargar y tocar el asset, B y C: un chip al azar · **02** REC ARM / STOP · **03** NEW SFX: un sonido nuevo del PRESET con el motor · **05** aplicar la herramienta · **13** C: tocar una pasada · **15** A: semilla nueva, B: guardar A, luego B · **16** tocar el patrón · **17** BATCH (A, C) o FIRE TEST (B) / detener · **02 ASSETS C**: cargar el USER elegido · las demás: aleatorizar el módulo (respeta locks) | |

**FACTORY RESET:** prende el FM-1 con **SEL** presionado (o presiónalo en los primeros 3 s) y sostenlo 2 s: dice
HOLD SEL: FACTORY RESET y luego FACTORY RESET. Todo como recién instalado: cada parámetro a su valor de fábrica
(también el tema, el slot y las páginas ocultas), sin locks, sin A / B ni gesto, en la página 01, y eso queda guardado
como sesión. Los samples grabados y los USER se quedan (un slot vuelve a su sonido con **05 SAMPLE LAB → FACTORY**).
Soltar SEL antes, o tocar otro botón, lo cancela.

**Un inicio limpio:** desde la 1.9.9.2 los valores de fábrica no traen efectos: el filtro en BYPASS, el OTT en BYPASS,
DLY MIX y REV MIX en 0. CLEAN ALL y FACTORY RESET dan un sonido seco; los assets ponen sus propios efectos.

| Entrada | |
| --- | --- |
| **MIDI in** | notas con velocity, pitch bend ±2, CC1 = MIX del LFO1, **CC11 = MORPH**, CC74 = FREQ del filtro, **CC16 / CC17 / CC18 = pad X / Y / tocar**, **CC19 = armar la grabación de gesto**, channel y poly pressure = aftertouch, CC123 = all notes off |
| **SysEx** | `F0 7D 4E 37 cmd … F7`: samples desde `web/index.html` (HELLO, BEGIN slot largo, DATA μ-law en 7 bits, END guardar) y de vuelta (LEN: largo y nombre del slot activo; READ pos: 128 muestras de 16 bits). También el respaldo de la página (PGET / PPUT: la sesión y los USER) |

## La página web: Chaos Pad, samples y respaldo

`web/index.html` (Web MIDI, sin instalar nada) tiene tres partes. **RESPALDO** guarda en un archivo `.nd07` tu sesión
(como está en el FM-1, con A / B y los locks) y tus 8 USER, y los regresa (puedes escoger solo la sesión o solo los
USER; un USER vacío en el archivo no borra nada). Las otras dos: **CHAOS PAD** (el pad XY a pantalla completa, una tira
de presión y un teclado de 13 notas con velocity según dónde tocas) y **SAMPLES** (arrastras cualquier audio, se
convierte a mono 22.05 kHz, lo escuchas tal como sonará y se manda a uno de los 8 slots por SysEx). El pad y la tira mueven
parámetros solo cuando la página CHAOS PAD está a la vista (ver [Páginas escondidas](#páginas-escondidas)).

| | Cómo |
| --- | --- |
| **Android** (lo mejor) | Cable USB-C a USB-C (o adaptador OTG) del teléfono al FM-1. Abre la página en **Chrome**, CONECTAR, acepta el permiso MIDI. El pad XY, la tira de presión, el teclado y ● GESTO funcionan con el dedo; ⛶ = pantalla completa. |
| **Computadora** | Chrome o Edge (Windows, Mac, Linux), cable USB normal. |
| **iPhone / iPad** | Safari no tiene Web MIDI. Usa una app de MIDI con pad XY (TouchOSC, Lemur, MIDI Designer…) con un adaptador USB y mándale CC16, CC17 y CC18. |
| **Inalámbrico** | El FM-1 no tiene Bluetooth ni WiFi usables en este firmware. Desde la computadora puedes rebotar: teléfono → (WiFi, p. ej. TouchOSC) → computadora → USB → FM-1. |

La página necesita **https** o **localhost** (regla de los navegadores para MIDI): para probarla en tu computadora,
`python3 -m http.server` y abre `localhost`. Para publicarla, ver [docs/DESARROLLO.md](docs/DESARROLLO.md).

## Tus propios samples de fábrica

Pon `01_NOMBRE.wav` … `08_NOMBRE.wav` en `samples/` (cualquier frecuencia, mono o estéreo, PCM 8/16/24-bit; NOMBRE
hasta 8 letras), corre `python3 tools/gen_samples.py` y haz push. Se convierten a 22.05 kHz y 16 bits, máximo 1.48 s,
y se guardan empacados sin pérdida (el script comprueba que se desempacan igual). Los sonidos afinados deben estar en
C4. Los actuales se generan por síntesis y sus WAV están en `samples/` para escucharlos: **PUNCH**, METAL, ZAP,
GLITCH, **SWORD**, VOX AH, BELL y DRONE.

Un slot con un sample tuyo (grabado o importado) tapa al de fábrica hasta que lo regresas con **05 SAMPLE LAB →
FACTORY**.

## Límites de esta versión

- **Monofónico:** una voz (YM2149, DMG y 2A03 reparten las teclas sostenidas en sus canales, como acorde). Polifonía
  multiplicaría el costo de CPU; podría venir como modo paráfono de 2–4 voces.
- **El FM-1 no tiene entrada de audio:** grabar = re-samplear su propia salida, o subir un archivo con `web/index.html`.
  Audio en vivo de la computadora al FM-1 (USB audio de entrada) existe en otro firmware (zp12) pero ocupa el lugar
  del USB audio de salida; queda como opción futura.
- **Un solo núcleo:** el AC791N tiene dos; el motor cabe en uno (peor caso ~1790 instrucciones por muestra).
- Samples a 22.05 kHz; las grabaciones del usuario se guardan en flash en 8-bit μ-law (1.48 s por slot). Los de
  fábrica son 16-bit, empacados sin pérdida.
- El BATCH se cronometra desde el loop principal: el inicio de cada golpe puede variar unos milisegundos (no afecta el
  corte por silencios).

## Páginas escondidas

Hay dos páginas que no aparecen: **RTPC** (un valor del juego, barrido o a mano, sobre tres destinos con curva) y
**CHAOS PAD + KEYS** (el pad XY por MIDI, la velocity de las teclas, el aftertouch y un gesto grabado). Se muestran con
**SEL + LFO** y se esconden igual; la sesión lo recuerda. Escondidas no hacen nada (el pad, el gesto, el aftertouch y
el RTPC dejan de mover parámetros); al mostrarlas, quedan en el botón LFO como 15 y 16, y las de SEQ se corren a 17–19.

## Documentación

| Documento | Qué tiene |
| --- | --- |
| [docs/MODULOS.md](docs/MODULOS.md) | cada motor (ENGINE A a D), PRINT, los macros, las páginas 02 ASSETS B y C, y lo que dibuja cada pantalla |
| [docs/CHIPS.md](docs/CHIPS.md) | cómo suena cada chip, lo que hace ND-07 y de dónde salen los números |
| [docs/GRABAR.md](docs/GRABAR.md) | cómo grabar el FM-1 para compararlo con el simulador |
| [CHANGELOG.md](CHANGELOG.md) · [docs/HISTORIA.md](docs/HISTORIA.md) | lo que cambió en cada versión; lo anterior a la 1.9 está en la historia |
| [docs/DESARROLLO.md](docs/DESARROLLO.md) | compilar y probar, el código, las reglas del chip, la CPU y cómo publicar |
| [docs/dinghy/](docs/dinghy/DINGHY.md) | la plataforma Dinghy, en inglés: API, reglas del chip, SMK-37 y cómo hacer tu propio firmware |
