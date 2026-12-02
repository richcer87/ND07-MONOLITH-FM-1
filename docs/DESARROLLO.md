# ND-07 // MONOLITH · FM-1 · desarrollo

Para quien compila, prueba o publica ND-07. Para usar el firmware, ve al [README](../README.md).

## Compilar y probar

```sh
sh tests/run_tests.sh                              # la suite completa (la misma que corre GitHub Actions)
sh tests/run_host.sh tests/scripts/nd07_v04.txt    # resonador, transient, DESTROY, MORPH y BATCH: build/host/nd07.wav y PNG
sh tests/run_host.sh tests/scripts/nd07_tour.txt   # el recorrido de los módulos anteriores
sh tests/run_host.sh tests/scripts/pad.txt         # el CHAOS PAD y el aftertouch por MIDI
sh tests/run_host.sh tests/scripts/import.txt      # un sample por SysEx, como lo manda la página web
sh tests/run_host.sh tests/scripts/chip.txt        # 02 ASSETS B: un NEW SFX de cada tipo; en DMG y YM2149
sh tests/run_host.sh tests/scripts/engines.txt     # 01 ENGINE: los chips de consola, una nota cada uno
sh tests/run_host.sh tests/scripts/nav.txt         # botones de grupo: un toque = siguiente juego, dos toques = siguiente módulo
sh tests/run_host.sh tests/scripts/intro.txt       # SPC700 y SCSP: el sample de arranque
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

## El código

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

## Reglas del chip

Solo enteros, sin división de 64 bits, sin constantes que parezcan direcciones de ROM ([docs/dinghy/RULES.md](dinghy/RULES.md));
revisado compilando a RISC-V de 32 bits sin FPU (-O1, -O2, -Os). Probado con 300 patches aleatorios con todos los
módulos: sin pasarse del techo del limitador, sin DC ni inestabilidad del resonador.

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
| ENGINE (un chip) | en lugar del oscilador: DMG, 2A03 y YM2149: un poco más por cada flanco (BLEP); SCSP +160 (con DSP); YM2612 +225; SPC700 +310 (con eco; el codificador BRR prueba sus cuatro filtros) | ENGINE ND07 = 0 |
| Delay / Flanger | ~80 / ~30 | MIX 0 = 0 |
| LAYER 2 / 3 | la FUENTE ×2 / ×3 (con SUPRSAW, lo más caro) | VOICES MONO = 0 · en SAMPLE sólo con STRETCH 1.00x |
| SHEPARD | ~ como SUPRSAW | — |
| SPACE | muy poco | DIST, OCCLUDE, PASS-BY en 0 = 0 |

PRINT (ENGINE C) cuesta poco (un muestreo, un convertidor y un filtro por muestra); en el aparato se ve en el pie de pantalla.

## Publicar

**Una sola vez:** en GitHub, **Settings → Pages → Build and deployment → Source: GitHub Actions**. Hasta entonces la
página no se publica (el firmware se sigue compilando igual y queda en Actions → **nd07-fwsc**).

El ciclo completo de una actualización: haces merge (o push) en `main` → GitHub Actions compila el firmware, corre las
pruebas y publica la página del instalador con ese `.fwsc` (unos 5 minutos) → abres la página → Instalar. La página
del instalador queda en `https://richcer87.github.io/ND07-MONOLITH-FM-1/install.html`.

La página de Chaos Pad y samples (`web/index.html`) se publica igual: en tu repositorio, Settings → Pages → "Deploy from
a branch", `main`, carpeta `/ (root)`, y ábrela en `https://TU_USUARIO.github.io/TU_REPO/web/`.

La página del instalador usa el protocolo de actualización de SLOOP (`web/fm1ota.js`, `web/fm1pkg.js`, Leo Kuroshita,
GPL-3.0), dentro de un solo archivo (`python3 tools/make_install_page.py` lo genera desde `web/install.src.html`), así que
también funciona abierta desde el disco. Solo acepta paquetes de ND-07 (`FM-1_4707N`) que traen el cargador de
actualización, y revisa los CRC del paquete antes de escribir.

**El FM-1 Firmware Hub** sirve para volver al oficial y para publicar ND-07 para otros: instala con un clic desde el
navegador, revisa el paquete y te deja volver al oficial. Pero no sirve para iterar: solo lista firmware probado en un
FM-1 real, lee el repositorio una vez por noche y ofrece la última *release* (las que crea `git tag vX.Y && git push
--tags`, con atestación de compilación). El envío empieza en `https://thefirmwarehub.com/submit/`; antes revisa
"Is my identity free?" para `FM-1_4707N`. `fmhub.json` ya tiene la ficha.

La identidad del paquete es `FM-1_4707N` (4707 = N D 0 7; `FM-1_950` ya es de CS-1).
