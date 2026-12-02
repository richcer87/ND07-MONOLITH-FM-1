# ND-07 // MONOLITH · FM-1 · v1.9.9.7

Firmware para el **M-VAVE FM-1**: un sampler y sintetizador para diseñar efectos de sonido de videojuegos. Es la
versión de bolsillo de la estación ND-07 // MONOLITH para REAPER, escrita en C entero para el chip JieLi AC79 (sin FPU).

19 páginas en el orden del trabajo: escoges el **ENGINE** (el motor de siempre o el chip de una consola: YM2149, YM2612,
SPC700, SCSP, DMG y 2A03, con su propia aritmética y acordes en los que tienen canales), un **ASSET** de partida o uno
de tus 8 **USER**, armas la fuente (osciladores, samples, granos),
le das forma, color y espacio, la mueves como la movería el juego (LFOs), la varías y la entregas (**VARIATION**, **PHYSICS**, **BATCH**).
Además: HAPPY ACCIDENT, locks de parámetros, 16 pasos de UNDO, FACTORY RESET y 5 temas (EVA-01 por defecto).

Construido sobre [Dinghy](https://github.com/zvenson/dinghy) (zvenson): USB, MIDI, actualizaciones, rescate USB,
pantalla y flash. Licencia GPL-3.0-only.

> **Estado: 1.9.9.7.** La 1.9.4 corre en un FM-1 (los siete motores, 3–16 % de CPU, y cinco de ellos medidos contra el
> simulador: el mismo tono y nivel); lo de después está probado en el simulador de host (audio WAV y capturas). El `.fwsc` se compila en
> GitHub Actions con la toolchain de JieLi. Instalar firmware es bajo tu propio riesgo: el
> [FM-1 Firmware Hub](https://thefirmwarehub.com) te regresa al firmware oficial, y mantener **OCT-** al encender entra
> al rescate USB. Las sesiones de la 1.1 en adelante se cargan.
>
> **Datos de otros firmwares:** ND-07 no lee lo que otro firmware personalizado haya guardado en la flash (sesiones,
> samples) y puede sobrescribirlo. Lo más limpio es instalarlo sobre el firmware oficial.

Lo que cambió en cada versión está en [CHANGELOG.md](CHANGELOG.md) (lo anterior a la 1.9, en
[docs/HISTORIA.md](docs/HISTORIA.md)). Cada página, cada motor y cada pantalla a detalle: [docs/MODULOS.md](docs/MODULOS.md).
Cómo suena cada chip y de dónde salen los números: [docs/CHIPS.md](docs/CHIPS.md).

## Instalar y actualizar

**Lo más sencillo: la página del instalador** (Chrome o Edge, sin instalar nada):
`https://richcer87.github.io/ND07-MONOLITH-FM-1/install.html`

1. Conecta el FM-1 por USB y presiona **Conectar FM-1**.
2. La página ya trae **la última compilación de `main`**. También puedes arrastrar cualquier `.fwsc` de ND-07.
3. Presiona **Instalar**. Tarda alrededor de un minuto y el FM-1 se reinicia solo. Si algo se corta, vuelve a conectar
   y presiona Instalar otra vez: termina la escritura que quedó a medias.

El ciclo completo de una actualización: haces merge (o push) en `main` → GitHub Actions compila el firmware, corre las
pruebas y publica la página con ese `.fwsc` (unos 5 minutos) → abres la página → Instalar.

> **Una sola vez:** en GitHub, **Settings → Pages → Build and deployment → Source: GitHub Actions**. Hasta entonces la
> página no se publica (el firmware se sigue compilando igual y queda en Actions → **nd07-fwsc**).

**En Windows, con doble clic:** `tools/ND07-Update.cmd` (junto a `tools/fm1_install.py`). Descarga la última
compilación y la instala; si arrastras un `.fwsc` encima, instala ese. Necesita Python 3 (instala `mido` y
`python-rtmidi` la primera vez). A mano: `py tools\fm1_install.py nd07.fwsc`.

La página usa el protocolo de actualización de SLOOP (`web/fm1ota.js`, `web/fm1pkg.js`, Leo Kuroshita, GPL-3.0),
dentro de un solo archivo (`python3 tools/make_install_page.py` lo genera desde `web/install.src.html`), así que
también funciona abierta desde el disco. Solo acepta paquetes de ND-07 (`FM-1_4707N`) que traen el cargador de
actualización, y revisa los CRC del paquete antes de escribir.

**¿Y el FM-1 Firmware Hub?** Para publicar ND-07 para otros, el Hub es lo mejor: instala con un clic desde el
navegador, revisa el paquete y te deja volver al oficial. Pero no sirve para iterar: solo lista firmware probado en un
FM-1 real, lee el repositorio una vez por noche y ofrece la última *release* (las que crea `git tag vX.Y && git push
--tags`, con atestación de compilación). El envío empieza en `https://thefirmwarehub.com/submit/`; antes revisa
"Is my identity free?" para `FM-1_4707N`. `fmhub.json` ya tiene la ficha.

**Emulador:** [joakimeriksson.github.io/fm1-emu](https://joakimeriksson.github.io/fm1-emu/) abre un `.fwsc` sin el
aparato.

### La página web: Chaos Pad, samples y respaldo

`web/index.html` (Web MIDI, sin instalar nada) tiene tres partes. **RESPALDO** guarda en un archivo `.nd07` tu sesión
(como está en el FM-1, con A / B y los locks) y tus 8 USER, y los regresa (puedes escoger solo la sesión o solo los
USER; un USER vacío en el archivo no borra nada). Las otras dos: **CHAOS PAD** (el pad XY a pantalla completa, una tira
de presión y un teclado de 13 notas con velocity según dónde tocas) y **SAMPLES** (arrastras cualquier audio, se
convierte a mono 22.05 kHz, lo escuchas tal como sonará y se manda a uno de los 8 slots por SysEx). El pad y la tira mueven
parámetros solo cuando la página CHAOS PAD está a la vista (ver el final de este archivo).

| | Cómo |
| --- | --- |
| **Android** (lo mejor) | Cable USB-C a USB-C (o adaptador OTG) del teléfono al FM-1. Abre la página en **Chrome**, CONECTAR, acepta el permiso MIDI. El pad XY, la tira de presión, el teclado y ● GESTO funcionan con el dedo; ⛶ = pantalla completa. |
| **Computadora** | Chrome o Edge (Windows, Mac, Linux), cable USB normal. |
| **iPhone / iPad** | Safari no tiene Web MIDI. Usa una app de MIDI con pad XY (TouchOSC, Lemur, MIDI Designer…) con un adaptador USB y mándale CC16, CC17 y CC18. |
| **Inalámbrico** | El FM-1 no tiene Bluetooth ni WiFi usables en este firmware. Desde la computadora puedes rebotar: teléfono → (WiFi, p. ej. TouchOSC) → computadora → USB → FM-1. |

La página necesita **https** o **localhost** (regla de los navegadores para MIDI). Lo más fácil: en tu repositorio,
Settings → Pages → "Deploy from a branch", `main`, carpeta `/ (root)`, y ábrela en
`https://TU_USUARIO.github.io/TU_REPO/web/`. También funciona abriéndola con `python3 -m http.server` en la computadora.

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

## Los motores y las pantallas

Lo que hace cada motor (ENGINE, A a D), PRINT, los macros, las páginas 02 ASSETS B y C, y lo que dibuja cada pantalla
están en [docs/MODULOS.md](docs/MODULOS.md).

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
| **SysEx** | `F0 7D 4E 37 cmd … F7`: samples desde `web/index.html` (HELLO, BEGIN slot largo, DATA μ-law en 7 bits, END guardar) y de vuelta (LEN: largo y nombre del slot activo; READ pos: 128 muestras de 16 bits) |

## Tus propios samples de fábrica

Pon `01_NOMBRE.wav` … `08_NOMBRE.wav` en `samples/` (cualquier frecuencia, mono o estéreo, PCM 8/16/24-bit; NOMBRE
hasta 8 letras), corre `python3 tools/gen_samples.py` y haz push. Se convierten a 22.05 kHz y 16 bits, máximo 1.48 s,
y se guardan empacados sin pérdida (el script comprueba que se desempacan igual). Los sonidos afinados deben estar en
C4. Los actuales se generan por síntesis y sus WAV están en `samples/` para escucharlos: **PUNCH**, METAL, ZAP,
GLITCH, **SWORD**, VOX AH, BELL y DRONE.

Un slot con un sample tuyo (grabado o importado) tapa al de fábrica hasta que lo regresas con **05 SAMPLE LAB →
FACTORY**: después de actualizar, hazlo en los slots 1 y 5 si ahí tenías algo tuyo y quieres oír PUNCH y SWORD.

## CPU

Medido en el host (instrucciones por muestra; la referencia de motores que caben en el FM-1 es ~1000–1500). Lo que
cuesta cada módulo encendido, sobre el patch por defecto (~1015). **Todo el motor es mono** (la salida manda la misma
señal a L y R): delay, flanger, reverb y OTT procesan un solo canal.

| Módulo | Costo | Cómo bajarlo |
| --- | --- | --- |
| OTT (PRE o POST FX) | ~270 | STYLE BYPASS o DEPTH 0 = 0 |
| Filtro 24 dB con ANALOG | ~265 | 12 dB: ~150 · **ANALOG 0** (lineal): −105 |
| Reverb | ~250 | REV MIX 0 = 0 |
| RESONATOR | ~210 | RES MIX 0 = 0 |
| SUPRSAW | +170 sobre SAW | — |
| DESTROY (todo encendido) | ~110 | cada parte apagada no cuesta |
| TRANSIENT | ~95 | ATTACK y SUSTAIN en 0 = 0 |
| 3-BAND EQ | ~50 por banda | una banda en 0 dB no cuesta; todo plano = 0 |
| ENGINE (un chip) | en lugar del oscilador: DMG +25; 2A03 ≤ +100 (la mezcla no lineal divide); YM2149 +100; SCSP +160 (con DSP); YM2612 +225; SPC700 +310 (con eco; el codificador BRR prueba sus cuatro filtros) | ENGINE ND07 = 0 |
| Delay / Flanger | ~80 / ~30 | MIX 0 = 0 |
| LAYER 2 / 3 (0.7, estimado) | la FUENTE ×2 / ×3 (con SUPRSAW, lo más caro) | VOICES MONO = 0 · en SAMPLE sólo con STRETCH 1.00x |
| SHEPARD (0.7, estimado) | ~ como SUPRSAW | — |
| SPACE (0.7) | muy poco | DIST, OCCLUDE, PASS-BY en 0 = 0 |

PRINT (ENGINE C) cuesta poco (un muestreo, un convertidor y un filtro por muestra); en el aparato se ve en el pie de pantalla.

## Límites de esta versión

- **Monofónico.** Polifonía multiplicaría el costo de CPU; podría venir como modo paráfono de 2–4 voces.
- **El FM-1 no tiene entrada de audio:** grabar = re-samplear su propia salida, o subir un archivo con `web/index.html`.
  Audio en vivo de la computadora al FM-1 (USB audio de entrada) existe en otro firmware (zp12) pero ocupa el lugar
  del USB audio de salida; queda como opción futura.
- **Un solo núcleo.** El AC791N tiene dos; usar el segundo (como JIANT o Melodee) toca el arranque, el linker y las
  interrupciones, y sin el aparato no hay forma de saber si es estable. Con el motor en bloques y en RAM el CPU alcanza
  (peor caso ~1790 instrucciones por muestra); el diseño está en `docs/DUALCORE.md` para cuando haga falta.
- Samples a 22.05 kHz; las grabaciones del usuario se guardan en flash en 8-bit μ-law (1.48 s por slot). Los de
  fábrica son 16-bit, empacados sin pérdida.
- El BATCH se cronometra desde el loop principal: el inicio de cada golpe puede variar unos milisegundos (no afecta el
  corte por silencios).

## Desarrollo

```sh
sh tests/run_host.sh tests/scripts/nd07_v04.txt    # resonador, transient, DESTROY, MORPH y BATCH: build/host/nd07.wav y PNG
sh tests/run_host.sh tests/scripts/nd07_tour.txt   # el recorrido de los módulos anteriores
sh tests/run_host.sh tests/scripts/pad.txt         # el CHAOS PAD y el aftertouch por MIDI
sh tests/run_host.sh tests/scripts/import.txt      # un sample por SysEx, como lo manda la página web
sh tests/run_host.sh tests/scripts/chip.txt        # 02 ASSETS B: un NEW SFX de cada tipo; en DMG y YM2149
sh tests/run_host.sh tests/scripts/engines.txt     # 01 ENGINE: los cinco chips, una nota cada uno
cc -DDINGHY_HOST -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o /tmp/ct tests/chips_test.c -lm && /tmp/ct   # los chips contra los números del hardware
sh tests/run_host.sh tests/scripts/variation.txt   # 15 VARIATION: teclas = variaciones con semilla
sh tests/run_host.sh tests/scripts/sustain.txt     # 03 LOOP SUSTAIN: START > LOOP > STOP
sh tests/run_host.sh tests/scripts/motion.txt      # RTPC (barrido) y 13 C SPACE (PASS-BY)
sh tests/run_host.sh tests/scripts/layers.txt      # 03 D: LAYER 3 y la onda SHEPARD
sh tests/run_host.sh tests/scripts/bounce.txt      # REC BOUNCE y BATCH con MATCH
sh tests/run_host.sh tests/scripts/overdub.txt     # REC OVERDUB
sh tests/run_host.sh tests/scripts/physics.txt     # 16 PHYSICS TRIGGER: BOUNCE, DEBRIS, SCATTER
sh tests/run_host.sh tests/scripts/lab.txt         # 05 SAMPLE LAB: REVERSE, 1/2 SPD, REVERT
sh tests/run_host.sh tests/scripts/modenv.txt      # 06 C MOD ENV y las recetas del HAPPY ACCIDENT
sh tests/run_host.sh tests/scripts/assets.txt      # 02 ASSETS: escoger, SEL carga y toca, HAPPY ACCIDENT en la familia
cc -O2 -DDINGHY_HOST -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o /tmp/at tests/assets_test.c -lm && /tmp/at   # los 19 como WAV + niveles
sh tests/run_host.sh tests/scripts/screens.txt     # todas las páginas y juegos (capturas para revisar el tema)
python3 tools/gen_screens_tour.py                  # regenera screens.txt si cambian las páginas
sh tests/run_host.sh tests/scripts/eva_states.txt  # EVA-01: perilla recién girada, lock, HAPPY ACCIDENT, modulación
python3 tools/gen_eva_font.py                      # regenera firmware/gen/eva_font.h (fuentes del tema EVA-01)
sh tests/run_host.sh tests/scripts/gesture.txt     # GESTURE del pad: grabado (SEL y CC19) y repetido por la nota
sh tests/run_host.sh tests/scripts/eq.txt          # 09 3-BAND EQ: LOW, MID, HIGH sobre ruido
sh tests/run_host.sh tests/scripts/export.txt      # el slot de vuelta como WAV (SysEx LEN / READ)
cc -O2 -Wall -o /tmp/sense_test tests/sense_test.c && /tmp/sense_test   # la velocity con presiones sintéticas
python3 tools/make_install_page.py && node tests/web_install_test.mjs   # la página del instalador (contra un FM-1 simulado)
python3 tools/gen_nd07_tables.py                  # tablas (seno, tanh, filtros, dB, μ-law...)
python3 tools/gen_samples.py                      # los samples de fábrica
```

`firmware/src/nd07.c` es la app; incluye, en orden, sus partes de `firmware/src/nd07/` (una sola unidad de
compilación, todo sigue `static`):

| archivo | qué tiene |
|---|---|
| `params.c` | los parámetros: rangos, nombres, páginas; cómo los lee el motor (Q8) |
| `coef.c` | ayudantes de DSP, el banco de samples, los coeficientes (k_update) |
| `voice.c` | los LFO y la voz: osciladores, sample, granos y efectos, muestra por muestra |
| `chips.c` | 01 ENGINE: los chips de las consolas |
| `chain.c` | la cadena por bloques (stage_src .. stage_out), PRINT, la interrupción de audio |
| `actions.c` | las notas y lo que hacen los controles: páginas, assets, recetas, sample lab, undo, locks |
| `screen.c` | la pantalla: encabezado, CRT, la capa de movimiento y su kit |
| `screen_parts.c` | los sólidos, los chips trabajando, las pantallas de actualización y de inicio |
| `draw.c` | cada página (draw_vis), las perillas, el pie |
| `session.c` | la sesión en flash, la entrada, el ciclo principal |

Reglas del chip: solo enteros, sin división de 64 bits, sin constantes que parezcan
direcciones de ROM (`docs/RULES.md`); revisado compilando a RISC-V de 32 bits sin FPU (-O1, -O2, -Os). Probado con 300
patches aleatorios con todos los módulos: sin pasarse del techo del limitador, sin DC ni inestabilidad del resonador.

La identidad del paquete es `FM-1_4707N` (4707 = N D 0 7; `FM-1_950` ya es de CS-1). Antes de publicar, revisa
"Is my identity free?" en el Firmware Hub. `fmhub.json` tiene la ficha para el Hub.

## Para quien lee hasta el final

Hay dos páginas que no aparecen: **RTPC** (un valor del juego, barrido o a mano, sobre tres destinos con curva) y
**CHAOS PAD + KEYS** (el pad XY por MIDI, la velocity de las teclas, el aftertouch y un gesto grabado). Se muestran con
**SEL + LFO** y se esconden igual; la sesión lo recuerda. Escondidas no hacen nada (el pad, el gesto, el aftertouch y
el RTPC dejan de mover parámetros); al mostrarlas, quedan en el botón LFO como 15 y 16, y las de SEQ se corren a 17–19.
