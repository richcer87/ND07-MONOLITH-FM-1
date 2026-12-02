# ND-07 // MONOLITH · FM-1 · los módulos a detalle

La referencia que antes estaba en el README: cada motor de la página 01, PRINT y los macros, las páginas 02 ASSETS B y
C, y lo que dibuja cada pantalla. Los controles del panel y el flujo de trabajo siguen en el [README](../README.md).

## ENGINE (página 01)

Lo primero es el motor. Con **ENGINE** (K1 en A) la voz la hace el chip de una consola, con sus partes y sus trucos;
**ND07** es el motor de siempre (03 OSC & SAMPLE). Los ASSETS, el HAPPY ACCIDENT y las recetas suenan sobre el motor
que escogiste y no lo cambian; un asset de ruido (EXPLODE, HIT, DEBRIS...) le pide al chip su ruido. Cada motor trae
sus siete perillas (A y B; al cambiar de motor empiezan en un punto que ya suena), y 03 le sigue prestando el sample,
sus puntos de loop y el SUSTAIN. La envolvente de 06 sigue siendo el VCA, así que con SUSTAIN al 100 % oyes la
envolvente del chip tal cual.

Cada cosa del chip está en un solo lugar: el chip en K1, su consola arriba de la pantalla, sus perillas en A y B, su
DAC en C y el driver en D. Con **ND07** no hay chip: la página muestra solo A (con la onda o el sample de 03, tal
cual suena) y el driver, que pasa a ser B.

| Motor | Consola | Perillas | Qué hace |
| --- | --- | --- | --- |
| **YM2149** | Atari ST, MSX | MIXER, NOISE, CHORD, ENV, E RATE, SID, DIGI | Tres cuadradas, el ruido LFSR de 17 bits y una envolvente de 32 pasos (8 formas). MIXER: TONE, NOISE, TONE+NS, **BUZZER** (la envolvente a la frecuencia de la nota: el bajo del Atari) y **SYNCBUZ** (la cuadrada reinicia la envolvente). CHORD reparte los tres canales (unísono, octava, quinta, acordes). **SID**: el volumen se abre y cierra cerca del tono (el PWM de SID-voice). **DIGI**: el sample por el registro de volumen (los *digi-drums*). |
| **YM2612** | Mega Drive / Genesis | ALGO, FDBK, RATIO, MOD LVL, MOD DEC, DT / CH3, SSG-EG | FM de 4 operadores con los 8 algoritmos y feedback en el operador 1. **DT / CH3**: de 1 a 30 el **DETUNE**, con la tabla DT1 del chip: unos Hz arriba o abajo según la nota, así que los graves baten más lento que los agudos (el coro de los metales y las cuerdas FM; en 10, 20 y 30, los DT1 1, 2 y 3); arriba de 30, **CH3**: cada operador con su propio pitch, fuera de la serie armónica (campanas, metal, motores). **SSG-EG**: las envolventes de los moduladores en loop, normal o invertida. ALGO **DAC PCM**: el canal 6 tocando el sample a 8 bits. En C, la cuarta perilla es **CHIP LFO**: el LFO del chip en 8 ajustes (VIB S, VIB, VIB DEEP, TREM, VIB+TREM, SLOW WOW, BUZZ 48, GROWL 72). |
| **SPC700** | Super NES | SRC RATE, BRR, PMON, ECHO, E TIME, E FDBK, FIR | Sin oscilador: toca **el sample** de 03 OSC & SAMPLE A (SAMPLE) a la tecla de cada nota, guardado a SRC RATE (22–4 kHz), codificado a **BRR** (4 bits, bloques de 16; GRIT lo engorda) y leído con la interpolación gaussiana del S-DSP. **LOOP** (03 C) decide si la nota se sostiene: SUSTAIN la repite mientras tienes la tecla. Al elegir el motor, si el SAMPLE es el PUNCH de fábrica (o el 7 BELL del SCSP), arranca con **6 VOX AH** en SUSTAIN. **PMON**: el pitch movido por otra voz. El **eco** con su FIR de 8 tomas (filtros como los que ponían los juegos), E TIME en pasos de 16 ms y feedback. |
| **SCSP** | Saturn | FM SRC, DEPTH, RATIO, LFO RATE, PLFO, ALFO, DSP | Sin oscilador: toca **el sample** de 03 OSC & SAMPLE A (SAMPLE) a la tecla de cada nota, como PCM de 16 bits con su fase modulada por cualquier onda (seno, saw, cuadrada, ruido o el mismo sample). **LOOP** (03 C) decide si la nota se sostiene: 1-SHOT la deja sonar una vez. Al elegir el motor, si el SAMPLE es el PUNCH de fábrica (o el 6 VOX AH del SPC700), arranca con **7 BELL** (campana FM) en 1-SHOT. Sin ningún sample, suena un seno. El LFO del slot: **PLFO** al pitch, **ALFO** al nivel. **DSP**: un programa de su DSP (CHORUS, FLANGER, MULTITAP, WATER: lo de "bajo el agua"). |
| **DMG** | Game Boy | DUTY, PULSE 2, WAVE, W VOL, NOISE, ENV, ZOMBIE | Dos pulsos (DUTY: 12.5, 25, 50 o 75 %), el canal de onda de 32 pasos de 4 bits con su volumen 100/50/25 %, el ruido LFSR (NOISE: LONG de 15 bits o SHORT de 7), la envolvente de volumen por hardware (64 Hz) y **ZOMBIE**: el volumen empujado hacia arriba hasta dar la vuelta. Sale por el capacitor de salida. |
| **2A03** | NES / Famicom | DUTY, PULSE 2, TRIANGLE, NOISE, DECAY, SWEEP, OUT | Dos pulsos (DUTY: 12.5, 25, 50 o 75 %; PULSE 2 al unísono, desafinado, una octava o una quinta arriba), el **triángulo** de 32 pasos de 4 bits (sin volumen: suena o no, como en la consola; NOTE o una octava abajo), el ruido LFSR de 15 bits con sus 16 periodos NTSC (NOISE: LONG o SHORT, el modo de 93 pasos), el **DECAY** de la envolvente por hardware (cuadros de 240 Hz) y el **SWEEP** de los pulsos. **OUT**: la salida de la NES (dos pasa-altos, 90 y 440 Hz: el sonido delgado de los bajos) o la de la Famicom (solo 37 Hz). |

**Acordes en los chips (1.9.8).** En YM2149, DMG y 2A03, cada tecla que sostienes toma un canal del chip, como en un
tracker: la más nueva es la voz (canal 1) y las dos de antes, la más reciente primero, toman los canales 2 y 3. YM2149:
sus tres cuadradas, en lugar de CHORD. DMG: el pulso 2 y luego la onda. 2A03: el pulso 2 y luego el triángulo. Cada
nota cae en la rejilla de periodos de su canal, así que el acorde desafina como en la consola. Es una sola envolvente
(la voz es una); con una tecla, los knobs mandan como siempre. YM2612, SPC700 y SCSP siguen siendo una voz.

**Con la aritmética de cada chip.** Lo que el chip hace con números se hace con sus números:

- **YM2149:** la tabla de su DAC medida (no la teórica de 1.5 dB); la nota pasa por su periodo de tono de 12 bits a
  2 MHz / 16, así que arriba desafina como el chip (un C7 suena a 2083 Hz y no a 2093); el ruido y la envolvente
  también con sus periodos enteros.
- **DMG:** la nota por su periodo de 11 bits, 131072 / (2048 − x) (un C7 suena a 2080.5 Hz); el ruido con uno de sus
  ocho divisores; el capacitor de salida con su constante real.
- **2A03:** la nota por el periodo de 11 bits del pulso, 1789773 / 16 / (t + 1) (un C7 suena a 2110.5 Hz, 14 cents
  arriba, como en la consola; bajo el periodo 8 el pulso se calla, como el chip); el triángulo a la mitad de esa
  velocidad; el ruido en el periodo de su tabla más cercano. Y la **mezcla no lineal** de la NES (las fórmulas de
  nesdev, medidas de la consola): los pulsos por un lado, triángulo y ruido por el otro, y ninguno de los dos suma
  derecho. Por eso el triángulo baja cuando el ruido sube, como en *Super Mario Bros.*
- **YM2612:** cada operador con las dos ROMs del chip (el seno en logaritmo y la exponencial, como en el *die*), la
  atenuación en pasos de 0.094 dB, el TOTAL LEVEL en pasos de 0.75 dB, el DECAY con la tabla de tasas del chip, la
  nota en su F-NUMBER de 11 bits, el feedback de 4π y el DAC de 9 bits con su *ladder*: +4 pasos de 0 para arriba y −3
  abajo, un hueco de 7 en el cruce por cero (la distorsión a volumen bajo; medido en Genesis Plus GX).
- **SPC700:** la tabla gaussiana de 512 entradas leída del SNES y los cuatro filtros del decodificador BRR, bit a bit
  (de snes_spc, LGPL); el codificador prueba los cuatro en cada bloque y se queda con el que regresa más cerca.
- **SCSP:** el LFO en sus 32 velocidades (0.17–172 Hz) y PLFO / ALFO en sus 8 profundidades.
- Las cuadradas (YM2149, DMG) ponen sus flancos donde caen, entre muestras, y no en la muestra más cercana: el chip
  no tiene aliasing a 44.1 kHz y aquí tampoco.

**Y lo que pasaba después del chip** (la 1.9.1), porque eso también es el sonido que recuerdas:

- **YM2149:** las tres salidas amarradas en un solo cable, como en el Atari ST y el MSX. Es una red de resistencias y
  no una suma: tres canales arriba suenan 1.89 veces uno, no 3. Usa el modelo de MAME con los resistores medidos de
  fpgaarcade. Por eso las notas juntas se aprietan y los *digi-drums* del ST distorsionan como en el ST.
- **YM2612:** la envolvente de la nota va dentro del chip, como atenuación de los portadores (en pasos de 0.094 dB),
  en lugar de un VCA después. Una nota que se apaga cruza el DAC de 9 bits y su *ladder* como en la consola, con su
  aspereza a volumen bajo. Después, el pasa-bajos del Mega Drive modelo 1 (un polo, ~6.1 kHz: el que se midió en
  un modelo 1 japonés VA1; las placas posteriores son más oscuras).
- **SPC700:** el S-DSP corre a sus 32 kHz: cada muestra se calcula a 32 kHz y se sostiene, el eco gira a 32 kHz con
  su FIR en el orden del hardware (FIR 0 a la más vieja), siete tomas que dan la vuelta a 16 bits y la última
  recortada, y la salida pasa por el filtro del SNES después del DAC (dos polos a 16 kHz).
- **2A03** (la 1.9.4): sale por los filtros de la NES (pasa-altos de 90 y 440 Hz, pasa-bajos de 14 kHz) o de la
  Famicom (pasa-altos de 37 Hz).
- **PRINT** usa los mismos filtros de salida (Mega Drive, SNES, NES).

Lo que queda fuera, con franqueza: el motor es **mono** (una voz de cada chip), así que el paneo duro del DMG y la
inversión de fase L/R del S-DSP no aplican. Del SCSP no están los 32 slots ni el DSP programable completo: son una voz
y cuatro programas fijos. Del YM2612, un canal y no seis, y corre a 44.1 kHz y no a sus 53 kHz. No es un emulador
ciclo a ciclo. Y una nota honesta: no puedo escuchar audio; la fidelidad sale de la documentación del hardware y del
código de los emuladores hechos a partir del silicio y de mediciones, y de pruebas (`tests/chips_test.c`) que
comparan contra sus números. El oído final es el tuyo: `docs/GRABAR.md` dice cómo grabar el FM-1 y
`tools/compare.py` mide la grabación contra el simulador o contra el chip de verdad.

**C (PRINT):** imprime todo lo que suena, efectos incluidos, por el DAC del mismo chip, al final de la cadena: como
si el SFX terminado se guardara en la consola y sonara de ahí. Usa la frecuencia de muestreo del chip (sin filtro
antialias, como el hardware), su DAC y su filtro de salida. **PRINT** es la mezcla (0 % = apagado, por defecto),
**RATE** la frecuencia y **GRIT** el DAC más grueso. No hay que escoger chip: es el del motor.

| DAC | Consolas | Qué emula | GRIT |
| --- | --- | --- | --- |
| **YM2149** | Atari ST, MSX | El registro de volumen usado como DAC (los *digi-drums* del ST), con los niveles medidos | 32 pasos de la envolvente → 16 del registro de volumen |
| **YM2612** | Mega Drive / Genesis | El canal DAC de 8 bits por el DAC de 9 bits con su *ladder*, y el filtro de salida del modelo 1 (~6.1 kHz) | 9 → 6 bits |
| **S-DSP** | Super NES | BRR (los cuatro filtros, el mejor por bloque) y la interpolación gaussiana con su tabla | BRR más grueso |
| **SCSP** | Saturn | PCM lineal con interpolación lineal | 16 → 8 bits |
| **DMG** | Game Boy | El canal de onda: samples de 4 bits, el volumen 100 / 50 / 25 % y el capacitor de salida (pasa-altos) | 16 → 8 → 4 niveles |
| **DMC** | NES / Famicom | El canal DMC: un contador de 7 bits que solo sube o baja 2 por muestra (1 bit por muestra, el *delta*), así que lo rápido se redondea en rampas; con el pasa-bajos de 14 kHz de la consola | — |

- **RATE:** la frecuencia del chip, en el rango que usaban sus juegos (YM2149 4–22 kHz, YM2612 4–26 kHz, S-DSP 8–32
  kHz, SCSP 11–44 kHz, DMG 2–16 kHz, DMC 4.2–33.1 kHz: sus 16 velocidades NTSC). Bajo = más aliasing, más época.
- **D: los macros del driver**, cuadro por cuadro al ritmo de la máquina (YM2149: los 50 Hz del Atari ST; DMG: 59.73
  Hz; 2A03: 60.10 Hz; los demás: 60), como los hacían los drivers de los juegos (y como los
  editan Furnace o FamiTracker). Tres macros de 16 pasos: **VOL** (0–15, por la envolvente: los 16 niveles de los
  chips), **PITCH** (±12 semitonos: los arpegios) y **TIMBRE** (lo de cada motor: el duty o el ruido del DMG y de las
  ondas CHIP, el MIXER del YM2149, el nivel de los moduladores del YM2612 en pasos de 3 dB); más **SWEEP**.
  K1 escoge el macro, K2 el paso, K3 su valor, K4 el largo: OFF, de 1 a 16 una vez (se queda en el último) o en
  loop. La pantalla los dibuja como barras: el largo encendido, el loop con su corchete, el paso que se edita
  enmarcado y el que suena en blanco. Sirven con cualquier motor; se guardan con el patch.

**02 ASSETS B (NEW SFX):** PRESET escoge el tipo (COIN, JUMP, LASER, HIT, POWERUP, EXPLODE, BLIP) y SEL genera uno
nuevo con el motor que tengas. En 03 OSC & SAMPLE, las ondas CHIP del motor ND07 toman de COLOR el ancho del pulso
(12.5, 25, 50, 75 %) y el reloj del ruido (de 75 % para arriba, el ruido corto).

**02 ASSETS C (USER):** ocho lugares para tus patches. K1 escoge USER 1..8 (cada uno dice su motor o EMPTY); **SAVE**
guarda ahí el patch completo y **SEL** lo carga y lo toca, como un asset: lo que tenga lock se queda y un UNDO lo
regresa. Están en su propia memoria del flash: CLEAN ALL y FACTORY RESET no los borran, y una versión futura los sigue
leyendo.

## Pantallas

Cada página tiene un objeto propio en líneas de un pixel que se mueve con el sonido, las perillas y las notas, y que
en silencio sigue respirando. La salida se analiza en cada cuadro (FFT de 256 puntos en 24 bandas, el nivel, los
ataques y el último segundo de ambos). Al girar una perilla, su celda se ilumina 1.2 s con el valor; la pantalla no se tapa. Con HAPPY ACCIDENT todo gira más rápido un momento.

| Página | Objeto |
| --- | --- |
| Inicio | el monolito se dibuja por sus orillas, dos órbitas y polvo alrededor, "ND-07" escrito con cursor y la versión; cualquier botón la salta |
| Actualización | los cinco pasos de la instalación, el monolito llenándose de verde y "DO NOT UNPLUG"; en naranja si falla, con su código |
| ENGINE | en A y B el chip como lo dibujaba su manual: los canales del YM2149 y la forma de su envolvente, el algoritmo del YM2612 con sus operadores encendidos por su envolvente, el bloque BRR y las tomas del FIR del SPC700, el slot y el programa del DSP del SCSP, los canales del DMG en segmentos de LCD y su wave RAM, los cuatro canales del 2A03 con el triángulo en escalones, el duty y la salida; con ND07, la onda o el sample de 03 tal cual; en C (PRINT) el DAC como pieza con sus pines y la salida en escalones; en D el pitch de los primeros 0.8 s y el sonido en bloques de 8 bits |
| ASSETS | un espectrómetro pequeño en la línea de estado; en B los siete tipos de NEW SFX y el motor en el que va a sonar · C: los 8 USER como un anillo de cartuchos que gira hasta poner al frente el elegido |
| OSC & SAMPLE | el oscilador como wavetable visto de lado: el ciclo al frente y detrás la misma onda con menos COLOR; el sample como tallos con punta; en D, un anillo de trazos por voz |
| GRAIN ENGINE | cada grano un aro que nace donde lee, sube y se encoge; las orillas del SPRAY punteadas |
| SAMPLE LAB | el slot como una tira, y la herramienta haciéndole su trabajo una y otra vez (como está, el cambio, como queda): REVERSE la voltea como carta, LOOP exprime lo que sobra, los fades dibujan su cuña, las velocidades la estiran o la aprietan, NORMALIZE la sube, REVERT y FACTORY la rebobinan |
| ENVELOPES | el ADSR con nodos; la etapa activa en blanco; la voz como un aro que crece; en D (TRANSIENT) una onda desde el ataque en cada golpe y la ganancia como aguja |
| RESONATOR | el cuerpo golpeado, un aro por modo, apilados como el material; cada aro tiembla mientras suena |
| DESTROY | una esfera de alambre a través del shaper: HARD la cuadra, FOLD la dobla, BITS la ajusta a una retícula |
| 3-BAND EQ | la respuesta (LOW, MID, HIGH sumadas) rellena, con una manija por banda, sobre el espectro en vivo en la misma escala |
| RES MOD FILTER | la curva del filtro como en una caja de filtro, con su brillo abajo; el sonido como columnas de puntos, brillantes donde la curva los deja pasar y apagados donde los corta; al moverse (LFO, envolvente, la perilla), la curva deja fantasmas que se desvanecen; el pico es una manija que vibra tanto como RES |
| OTT | cilindro, prisma y pirámide de alambre; flechas de lo que sube y baja la ganancia |
| DELAY + FLANGER | los ecos como losas hacia un punto de fuga |
| REVERB | la sala como túnel de marcos: SIZE los separa, DECAY los mantiene encendidos; en C (SPACE) frentes de onda desde la fuente que se juntan delante al pasar (Doppler) |
| LFO 1 + 2 | un armonógrafo con el rastro de la pluma |
| VARIATION | la semilla como constelación; en MORPH, un cubo que se vuelve octaedro |
| PHYSICS | un tallo por golpe y una pelota que salta entre ellos |
| BATCH | una onda en cada golpe nuevo |

