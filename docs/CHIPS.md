# Los chips: qué los hace sonar como suenan

Notas de la revisión de la 1.9.9 en adelante. Para cada chip: lo que define su sonido según las mediciones del hardware y los
emuladores más precisos, lo que hace ND-07 y lo que falta. Los números vienen de las fuentes del final; nada de esto
sale de oído. Para comparar contra el FM-1 de verdad está `docs/GRABAR.md` y `tools/compare.py`.

## YM2149 (Atari ST, MSX)

| Qué | El chip | ND-07 |
|---|---|---|
| Tono | contador de 12 bits a reloj / 8; la cuadrada cambia cada periodo: f = reloj / (16 · TP); TP 0 suena como 1 | igual, a 2 MHz (el ST); la nota cae en el periodo más cercano; la cuadrada va con BLEP (abajo) |
| Ruido | LFSR de 17 bits, entrada = bit 0 XOR bit 3, salida = bit 0 (verificado en AY-3-8910 y YM2149, MAME); avanza a la mitad del ritmo del tono: reloj / (16 · NP) | igual |
| Volumen | 32 pasos logarítmicos en la envolvente (el AY tiene 16) | la tabla de 32 de MAME |
| Mezcla | las tres salidas atadas con resistencias, no sumadas: dos canales salen 1.9 veces uno | el modelo de resistencias de MAME |
| Driver | la música del ST corría en el VBL: 50 Hz (PAL); los archivos YM guardan un cuadro cada 882 muestras a 44.1 kHz | **1.9.9:** los macros a 50 Hz (antes 60) |

**1.9.9.6:** la onda cuadrada del tono va con BLEP: cada flanco cae donde le toca, como un escalón pasado por una tabla de 64 filas con interpolación lineal. En la referencia del simulador (C4 / C5) el aliasing baja de −33 / −30 a −48 / −45 dB, y los niveles no cambian.

## YM2612 (Mega Drive / Genesis)

| Qué | El chip | ND-07 |
|---|---|---|
| Operadores | seno en logaritmo y exponencial en ROM (leídas del *die*: Nuked-OPN2) | las mismas tablas |
| Salida | cada canal truncado de 14 a 9 bits y multiplexado por un DAC interno | igual |
| *Ladder* | el YM2612 discreto suma +4 pasos (de 9 bits) cuando la salida es 0 o positiva y −3 cuando es negativa: un hueco de 7 en el cruce por cero. Es la aspereza de las notas quietas y los *fade-outs* (Genesis Plus GX, "discrete YM2612") | **1.9.9:** +4 / −3, centrado (el capacitor de salida se lleva la media de DC). Antes era un solo paso |
| Filtro | modelo 1: un polo (6 dB/oct). En Genesis Plus GX, 45 % a 48 kHz sigue la curva de un modelo 1 japonés VA1 hasta 12 kHz (~6.1 kHz de corte); el 60 % por defecto corresponde a placas posteriores. El modelo 2 tiene dos polos y es más oscuro | **1.9.9:** ~6.1 kHz (antes ~3.9 kHz, el de las placas tardías) |
| DETUNE | DT1 por operador: la tabla de 4 × 32 pasos de fase por *key code* (MAME, `fm.c`): unos Hz según la nota | **1.9.9.3:** DT / CH3 de 1 a 30 con esa tabla (10, 20, 30: DT1 1, 2, 3; entre ellos, intermedio); los operadores 0, +DT, −DT, +DT / 2 |
| LFO | 8 velocidades (3.98, 5.56, 6.02, 6.37, 6.88, 9.63, 48.1, 72.2 Hz); PMS en 8 profundidades de tono, AMS en 4 de volumen (0, 1.4, 5.9, 11.8 dB) | **1.9.9.4:** CHIP LFO, 8 ajustes de driver con esas velocidades y profundidades; el tono en un triángulo de 32 escalones, el volumen en uno de 0 a 126 sobre las portadoras |
| No está | los 53 267 Hz propios (ND-07 calcula a 44.1 kHz) | pendiente |

## SPC700 / S-DSP (SNES)

| Qué | El chip | ND-07 |
|---|---|---|
| Interpolación | la tabla "gaussiana" de 512 entradas leída del SNES, sobre 4 muestras, con el desborde de 16 bits del original | la tabla y la fórmula de snes_spc, bit por bit |
| BRR | bloques de 16 muestras, 4 bits, 4 filtros | el codificador prueba los 4 filtros por bloque y se queda con el más cercano; el decodificador es el del chip |
| Eco | FIR de 8 coeficientes en el orden del hardware, con el desborde de 16 bits | igual, a 32 kHz |
| Salida | 32 kHz, el filtro analógico de ~16 kHz | igual |
| No está | el generador de ruido del S-DSP, las curvas exactas de ADSR/GAIN (la envolvente es la de ND-07, exponencial en el decay) | pendiente |

## SCSP (Saturn)

PCM lineal de 16 a 8 bits con interpolación lineal, FM entre slots, los LFO y algunos programas del DSP. No hubo
cambios en esta revisión.

## DMG (Game Boy)

| Qué | El chip | ND-07 |
|---|---|---|
| Pulsos | 8 pasos por ciclo; duty 12.5 / 25 / 50 / 75 % (00000001, 10000001, 10000111, 01111110) | los anchos; los bordes caen donde deben y van con BLEP (band-limited) |
| DAC | 4 bits por canal, 0 → −1.0 y 15 → +1.0 | unipolar por canal y el capacitor quita la DC |
| Filtro | el capacitor de salida: factor 0.999958 por ciclo a 4 194 304 Hz en el DMG (0.998943 en GBC); a 44.1 kHz, ~0.996 | 32640 / 32768 = 0.9961: el del DMG |
| Ruido | LFSR de 15 bits (o 7), bit 0 XOR bit 1; divisor 8, 16, 32 ... 112 desplazado | igual |
| Driver | el VBL del Game Boy: 59.73 Hz | **1.9.9:** los macros a 59.73 Hz (738 muestras) |
| No está | la carga y descarga de los DAC al prenderse (SameBoy aún las aproxima) | — |

**1.9.9.6:** los pulsos van con BLEP (tabla de 64 filas, interpolación lineal). En la referencia del simulador (C4 / C5) el aliasing baja de −33 / −30 a −58 / −57 dB, y los niveles no cambian.

## 2A03 (NES / Famicom)

| Qué | El chip | ND-07 |
|---|---|---|
| Pulsos | periodo de 11 bits, 16 · (t + 1) ciclos de CPU; t < 8 calla el canal | mismo periodo; los flancos van con BLEP, después de la curva de mezcla (abajo) |
| Sweep | el pulso 1 resta en complemento a uno (−c − 1), el pulso 2 en complemento a dos (−c); un objetivo mayor que $7FF calla el canal | **1.9.9:** el pulso 1 resta −c − 1 (antes −c) |
| Triángulo | 32 pasos de 4 bits, sin volumen | igual |
| Ruido | LFSR de 15 bits, toma en el bit 1 o en el 6 (modo corto); 16 periodos NTSC | igual |
| Mezcla | no lineal: pulsos por un lado, triángulo + ruido + DMC por otro (fórmulas de nesdev) | igual |
| Filtros | NES: pasa-altos de 90 y 440 Hz, pasa-bajos de 14 kHz; Famicom: 37 Hz | igual |
| Driver | NTSC: 60.10 Hz | **1.9.9:** los macros a 60.10 Hz (734 muestras) |
| No está | el contador de longitud, el contador lineal del triángulo | — |

**1.9.9.6:** los pulsos se limitan después de la curva no lineal de la mezcla del NES, con un escalón de la altura de esa curva: la consola dobla los pulsos antes de cualquier filtro, y esa curva tampoco agrega aliasing. En la referencia del simulador (C4 / C5) el aliasing baja de −31 / −30 a −59 / −59 dB, y los niveles no cambian.

## Lo que queda para después

- YM2612: calcular a sus 53 267 Hz propios.
- S-DSP: el ruido y las curvas de ADSR/GAIN.
- Calibrar todo contra el FM-1 con las tomas de `docs/GRABAR.md`.

## Referencias de Furnace

- **NES (2A03):** pulso de 12.5 %, C5 y C6. El tono ya coincidía a 0.02 Hz (522.71 Hz y 1045.41 Hz, el periodo NTSC).
  El aliasing inarmónico pasa de −27 a −56 dB en C5 y de −26 a −58 dB en C6; Furnace da −55 y −58 dB. El armónico 8 del
  pulso de 12.5 % queda en −92 dB, un cero real como en Furnace (antes −44 dB). La energía por banda arriba de 4 kHz
  queda a 1–2 dB de Furnace.
- **YM2612 contra YM2610 (Neo Geo):** el piso de armónicos del *ladder* del YM2612 de Furnace queda en unos −52 dBFS en
  el tercer armónico, contra la fundamental inicial de la nota en −10.6 dBFS: unos −41 dB por debajo. El nuestro queda
  unos −43 dB por debajo de una fundamental a escala completa. Son iguales a unos 2 dB si el parche por defecto de
  Furnace tiene la portadora cerca del nivel máximo, algo que la grabación sola no confirma. El YM2610 cae más allá de
  −100 dB. No se cambió en esta revisión.
- **SNES y GBA:** las tomas de Furnace salieron idénticas entre sí y con contenido hasta 20 kHz, algo que un SNES real
  (DSP a 32 kHz) no puede producir. No se usaron.

## Fuentes

- MAME, `ay8910.h` / `ay8910.cpp` (LFSR del AY y del YM2149): https://git.redump.net/mame/plain/src/devices/sound/ay8910.h
- cpcwiki, PSG: https://cpcwiki.eu/index.php/PSG
- ym2149-rs (emulador del YM2149 del Atari ST, basado en AtariAudio de Arnaud Carré): https://docs.rs/crate/ym2149/latest
- Genesis Plus GX, `ym2612.c` (DAC de 9 bits y *ladder* del YM2612 discreto): https://grok.dragonflybsd.org/xref/dports/games/libretro-genesis_plus_gx/Genesis-Plus-GX-7f83bc5/core/sound/ym2612.c
- Mediciones del filtro del modelo 1 (foro de libretro, hilo de Genesis Plus GX): https://forums.libretro.com/t/genesis-plus-gx-where-is-the-audio-lowpass-filter/12169?page=3
- Nuked-OPN2 (YM3438 / YM2612 desde el *die*): https://github.com/nukeykt/Nuked-OPN2
- snes_spc 0.9.0 (Shay Green), tabla gaussiana y BRR; nesdev, tabla gaussiana: https://nesdev.nes.science/f12/t10586.xhtml
- gbdev, Game Boy sound hardware: https://gbdev.gg8.se/wiki/articles/Gameboy_sound_hardware
- nesdev, APU Sweep: https://www.nesdev.org/wiki/APU_Sweep
- nesdev, APU Pulse: https://www.nesdev.org/wiki/APU_Pulse
