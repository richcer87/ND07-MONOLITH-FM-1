# ND-07 // MONOLITH · FM-1 · historial de cambios

## v1.9.9.8: limpieza

- **README reordenado:** arriba, "Lo que tienes que saber" con lo que hay que saber antes de instalar o usar el firmware.
- **Desarrollo fuera del README:** pruebas, código, reglas del chip, CPU y cómo publicar pasan a `docs/DESARROLLO.md`.
- **Dinghy:** su documentación (API, reglas, SMK-37, MAKE-IT-YOURS) pasa a `docs/dinghy/`.
- **Se quita:** `docs/DUALCORE.md` (un plan que no se hizo) y un workflow duplicado de `.github` que no corría.
- **MODULOS:** datos viejos corregidos: los pulsos y cuadradas van con BLEP, y el ladder del YM2612 es un hueco centrado.
- **Código:** fuera lo que ya no se usaba (una función del arpegio que quedó sin llamar, dos tablas que nadie leía y
  un generador al azar repetido); comentarios al día (la navegación, los macros de D a la
  velocidad de cada máquina, el BLEP, los CC19 y CC123 en la lista MIDI). El sonido y las pantallas no cambian: los 30
  scripts de prueba dan el mismo audio y las mismas capturas, byte por byte.

## v1.9.9.7: SNES y Saturn arrancan con su propio sample

- **Sin oscilador:** el SPC700 y el SCSP tocan el SAMPLE de 03 OSC & SAMPLE A a la tecla de cada nota, como los chips
  reales. Con un golpe corto en 1-SHOT, cada tecla es un golpe: así sonaban muchos juegos con drums afinados por tecla.
- **LOOP decide:** en 03 OSC & SAMPLE C, LOOP (1-SHOT, LOOP o SUSTAIN) manda si la nota se sostiene. SUSTAIN la repite
  mientras tienes la tecla y luego suena hasta el final.
- **Sample de arranque:** al elegir SPC700 o SCSP en 01 ENGINE A, si el SAMPLE es el PUNCH de fábrica (o el que puso
  el otro de los dos), el motor pone el suyo. SPC700 → 6 VOX AH (un "ah" cantado) en SUSTAIN, que dura lo que la tecla,
  con BRR y eco. SCSP → 7 BELL (campana FM) en 1-SHOT. Un sample tuyo o cualquier otro slot que hayas escogido se queda igual.
- **Seno de respaldo:** el SCSP toca un seno solo cuando no hay ningún sample cargado.

## v1.9.9.6: pulsos sin aliasing (2A03, DMG, YM2149)

- **BLEP en los pulsos:** cada flanco cae donde le toca, como un escalón pasado por una tabla de 64 filas leída con
  interpolación lineal (sinc con ventana, corte 0.40 fs, Kaiser 9; `tools/gen_nd07_tables.py`). Aplica a los pulsos del
  2A03, del DMG y al tono del YM2149 (con MIXER TONE). Antes era un promedio de caja.
- **2A03 después de la mezcla:** los pulsos se limitan después de la curva no lineal de la mezcla del NES, con un escalón
  de la altura de esa curva. La consola dobla los pulsos antes de cualquier filtro, y esa curva tampoco agrega aliasing.
- **Aliasing contra Furnace (NES):** con el pulso de 12.5 %, el aliasing inarmónico pasa de −27 a −56 dB en C5 y de −26 a
  −58 dB en C6; Furnace da −55 y −58 dB. El armónico 8 del pulso queda en un cero real (−92 dB; antes −44 dB), como en
  Furnace. En el simulador (C4 / C5): YM2149 −33 / −30 → −48 / −45 dB, DMG −33 / −30 → −58 / −57 dB, 2A03 −31 / −30 → −59 / −59 dB.
- **Niveles y tono:** los niveles no cambian (dentro de 0.02 dB) y la energía por banda arriba de 4 kHz queda a 1–2 dB de
  Furnace. El tono ya coincidía a 0.02 Hz: 522.71 Hz y 1045.41 Hz. Los demás motores son idénticos, byte por byte.
- **Retardo:** esos pulsos salen 8 muestras (0.18 ms) más tarde.

## v1.9.9.5: navegación dentro del módulo

- **Botones de grupo:** un toque pasa al siguiente juego de perillas del módulo (A → B → C → D → A). Antes, después del
  último, pasaba al siguiente módulo del botón.
- **Dos toques rápidos:** dos toques seguidos (menos de 300 ms) en el mismo botón van al siguiente módulo de su grupo,
  empezando en A. Un módulo con un solo juego de perillas pasa al siguiente con un toque.
- **Otro grupo:** un botón de otro grupo va a su primer módulo, en A. **SELECT** y **SEL + SELECT** no cambian.
- La ayuda de SEL sostenido nombra el doble toque: "BUTTON x2: NEXT MODULE".

## v1.9.9.4: el LFO del YM2612 y la pantalla de USER

- **CHIP LFO** (01 ENGINE, C, la cuarta perilla; solo con el YM2612): el LFO del chip como lo ponía un driver, en 8
  ajustes: VIB S, VIB, VIB DEEP, TREM, VIB+TREM, SLOW WOW, BUZZ 48 y GROWL 72. Usa las 8 velocidades del chip (3.98 a
  72.2 Hz), la profundidad de PMS en cents y la de AMS (1.4, 5.9, 11.8 dB) sobre las portadoras, con el triángulo en
  escalones del chip. Con los demás motores la perilla dice "-". En OFF suena igual que antes, byte por byte.
- Ocupa un lugar reservado de la sesión: las sesiones guardadas lo cargan en OFF.
- **02 ASSETS C (USER)**: los 8 USER como un anillo de cartuchos visto desde arriba que gira hasta poner al frente el
  elegido; octágonos con la inicial del motor donde hay un patch, rombos punteados donde está vacío; el del frente
  respira. Abajo, su nombre y su motor.

## v1.9.9.3: respaldo, DETUNE del chip y orden

- **RESPALDO** en la página web (`web/index.html`): exporta a un archivo `.nd07` la sesión (como está en el FM-1, con
  A / B y los locks) y los 8 USER; lo importa de vuelta (la sesión, los USER o ambos; un USER vacío no borra nada). Por
  SysEx: PGET, PPUT, PDATA, PEND; lo que entra se revisa (tamaño, marca, versión) antes de escribirse.
- **DETUNE del YM2612 con la tabla DT1 del chip** (en lugar de cents): unos Hz según la nota, así que los graves baten
  más lento que los agudos, como en el Mega Drive. En 10, 20 y 30, los DT1 1, 2 y 3. Con DT / CH3 en 0 suena igual que
  antes, byte por byte.
- La ayuda de SEL sostenido nombra los USER (02 C) y el FACTORY RESET (SEL al prender).
- Orden en la documentación: el README es la guía rápida; cada motor y cada pantalla pasan a `docs/MODULOS.md`; lo
  anterior a la 1.9 del historial, a `docs/HISTORIA.md`. `docs/GRABAR.md`: las tomas de referencia se comparan solo
  entre la misma versión (desde la 1.9.9.2 el inicio es seco).

## v1.9.9.2: FACTORY RESET, USER y un inicio limpio

- **FACTORY RESET:** SEL presionado al prender (o en los primeros 3 s), sostenido 2 s. Todo como recién instalado y
  guardado así; los samples grabados y los USER se quedan. Soltar antes u otro botón lo cancela.
- **02 ASSETS C, USER:** ocho patches tuyos. SAVE guarda ahí, SEL carga y toca (respeta locks, con UNDO). Cada uno
  muestra su motor. Viven aparte de la sesión, en su propio lugar del flash.
- **Un inicio limpio:** los valores de fábrica ya no traen filtro, OTT, delay ni reverb (antes REV MIX 18 %, DLY MIX
  15 %, el filtro LP y el OTT). CLEAN ALL y FACTORY RESET suenan secos. Los assets no cambian: siempre ponían sus
  efectos desde cero.
- CLEAN ALL y el RESET de módulo no mueven el USER elegido.
- Sesiones de la 1.9.3 a la 1.9.9.1: se cargan igual (prueba en `chips_test`). Pruebas nuevas: `user.txt` y
  `reset.txt`.

## v1.9.9.1: DETUNE en el YM2612

- **DT / CH3** (YM2612, B): de 1 a 30 es el **DETUNE**, cada operador unos cents fuera (hasta +12 / −8 / +4 cents a 30):
  el coro de los metales y las cuerdas FM. Arriba de 30 es CH3 como antes (cada operador con su propio pitch). La
  perilla dice "9 DT" o "45 %".
- Las sesiones guardadas antes pasan CH3 al nuevo tramo y suenan igual (prueba en `tests/chips_test.c`).
- RANDOM en el YM2612: la mitad sin DT / CH3, un tercio con DETUNE, el resto con CH3.
- Un acorde de 3 notas en el YM2149 cuesta ~90 instrucciones más por muestra que una nota (medido con callgrind).
- Las versiones ahora pueden ser X.Y.Z.W (`tools/build.py --release 1.9.9.1`).
- Limpieza: los comentarios de `nd07.c` y `chips.c` nombran el 2A03, los acordes y el ritmo del driver por máquina.

## v1.9.9: los chips, revisados contra sus fuentes

Revisión de cada chip contra las mediciones del hardware y los emuladores más precisos (MAME, Genesis Plus GX,
Nuked-OPN2, snes_spc, gbdev, nesdev). Lo que se encontró, chip por chip y con fuentes, está en `docs/CHIPS.md`.

- **YM2612:** el *ladder* del YM2612 discreto como se midió: +4 pasos de 9 bits de 0 para arriba y −3 abajo (antes un
  solo paso). Las notas quietas y las colas suenan más ásperas, como en la consola. También en PRINT YM2612.
- **YM2612:** el pasa-bajos del modelo 1 sube a ~6.1 kHz (antes ~3.9 kHz, el de placas posteriores): más brillo.
- **Macros del driver al ritmo de cada máquina:** YM2149 a 50 Hz (el VBL del Atari ST), DMG a 59.73 Hz, 2A03 a 60.10
  Hz; los demás siguen a 60. Los arpegios del YM suenan como en el ST.
- **2A03:** el sweep del pulso 1 baja en complemento a uno (−c − 1), como el chip.
- Ya estaban bien y se verificaron: el LFSR y la mezcla del YM2149, la tabla gaussiana, el BRR y el eco del S-DSP, el
  capacitor de salida y el ruido del DMG, la mezcla no lineal y los filtros del 2A03.

## v1.9.8: acordes en los chips

- **YM2149, DMG y 2A03 tocan acordes:** cada tecla sostenida toma un canal del chip, como en un tracker. La más nueva es
  la voz (canal 1); las dos anteriores, la más reciente primero, los canales 2 y 3. YM2149: las tres cuadradas (en lugar
  de CHORD). DMG: pulso 2, luego la onda (si WAVE está en OFF, toca la triangular a 50 %). 2A03: pulso 2, luego el
  triángulo. Cada nota en la rejilla de periodos de su canal: el acorde desafina como en la consola.
- Una sola envolvente para el acorde (la voz sigue siendo una). Con una tecla, nada cambia: las pruebas de una nota dan
  el mismo audio, byte por byte, que la 1.9.7.
- La pantalla A de cada chip enciende los canales que el acorde usa.
- Prueba nueva: `tests/scripts/chord.txt` (C4, E4, G4 en cada uno).

## v1.9.7: el código en partes

- `firmware/src/nd07.c` (6,300 líneas) en diez partes en `firmware/src/nd07/`: parámetros, coeficientes, voz, chips,
  cadena, acciones, pantalla, partes de pantalla, páginas y sesión. nd07.c las incluye en orden: sigue siendo una sola
  unidad de compilación, así que nada cambia. Las 25 pruebas del simulador dan el mismo audio y las mismas pantallas,
  byte por byte, que la 1.9.6.
- La revisión de registros de `tools/build.py` y `tools/gen_screens_tour.py` leen también las partes.

## v1.9.6: dos pantallas nuevas y calibrar contra las grabaciones

- **10 RES MOD FILTER:** fuera la topografía. La curva como en una caja de filtro, con brillo abajo; el sonido en
  columnas de puntos, encendidos donde pasa y apagados donde el filtro los corta; cuando la curva se mueve deja
  fantasmas que se desvanecen (el barrido del LFO o de la envolvente se ve como un abanico); el pico es una manija que
  vibra con RES.
- **05 SAMPLE LAB:** fuera el anillo girando. El slot como una tira y la herramienta trabajándola en bucle: REVERSE la
  voltea como carta, LOOP aprieta la región hasta los bordes, FADE IN / OUT cierran su cuña, HALF / DOUBLE la estiran o
  la encogen, NORMALIZE la sube a escala completa, REVERT y FACTORY la rebobinan. El signo de la herramienta a la
  izquierda; la cabeza que toca, encima.

- `tools/compare.py` alinea las dos tomas solo (por la envolvente de nivel) y empareja las notas por tiempo, no por
  orden: una nota que se partió en dos ya no recorre las siguientes. El pitch es la mediana de cuadros de 100 ms y
  dice cuánto se mueve (avisa si hay vibrato). Da la diferencia de ganancia general entre las tomas.
- La toma de referencia (`ref.txt` y `docs/GRABAR.md`) empieza con **CLEAN ALL** en lugar del asset SYNTH: sin
  vibrato ni glide, y sin perillas que mover a mano. 14 notas; las tomas de la 1.9.5 (15, con SYNTH) se siguen leyendo.

## v1.9.5: dos samples nuevos y CLEAN ALL

- **Samples de fábrica:** el slot 1 es **PUNCH** (un golpe cuerpo a cuerpo: el cuerpo de 140 a 55 Hz, la palmada en
  1.6 kHz y un chasquido encima) y el 5 es **SWORD** (el swish de una espada que sube y su "shing" metálico afinado en
  C4, con raspón). Reemplazan a BOOM y WHOOSH; los demás suenan igual. Si tenías un sample tuyo en esos slots, sigue
  ahí: **05 SAMPLE LAB → FACTORY** trae el nuevo.
- **CLEAN ALL:** **SEL + OCT−** dos veces antes de 1 s. La primera resetea el módulo de la página (como siempre, y el
  aviso dice "AGAIN: ALL"); la segunda manda todos los parámetros de todas las páginas a su valor de fábrica, con lock
  o sin él, y detiene todo lo que suena. Se quedan el slot de sample, el tema, las páginas escondidas, los locks y A /
  B. Un solo **SEL + REC** lo deshace todo. La ayuda de SEL sostenido lo muestra.
- `docs/GRABAR.md`: la toma 1 con el slot 1 de fábrica (PUNCH) y el motor 2A03; la toma 2 con LFO 1 y GLIDE en 0, el
  mismo duty en los dos lados y medio segundo entre notas.
- Los motores suenan igual que en la 1.9.4.

## v1.9.4: la NES

- **ENGINE 2A03** (NES / Famicom): dos pulsos con su duty y su sweep, el triángulo de 32 pasos, el ruido de 15 bits
  con sus 16 periodos y la envolvente por hardware a 240 Hz. La nota cae en el periodo de 11 bits del chip (un C7
  suena 14 cents arriba, como en la consola).
- La **mezcla no lineal** de la NES (nesdev): pulsos por un lado, triángulo y ruido por otro; no suman derecho.
- **OUT:** los filtros de la NES (90 y 440 Hz abajo, 14 kHz arriba) o los de la Famicom (37 Hz).
- **PRINT DMC:** el canal delta de 7 bits a sus 16 velocidades.
- Los macros de D sirven con el 2A03: TIMBRE es el duty, solo triángulo o el ruido largo / corto.
- Los demás motores suenan igual que en la 1.9.3.

## v1.9.3: los macros del driver

- **ENGINE D es el editor de macros**, cuadro por cuadro a 60 Hz: VOL, PITCH y TIMBRE de 16 pasos cada uno, con su
  largo (una vez o en loop), y SWEEP. K1 el macro, K2 el paso, K3 el valor, K4 el largo; la pantalla los dibuja como
  barras y marca el paso que suena.
- **TIMBRE** es de cada motor: el duty o el ruido (DMG y las ondas CHIP de ND07), el MIXER (YM2149), el nivel de los
  moduladores en pasos de 3 dB (YM2612).
- ARP y STEPS ya no son perillas: son macros. Las sesiones anteriores, los assets y los NEW SFX los convierten solos
  (el mismo arpegio, el mismo paso de volumen); STEPS a 30 y 15 Hz queda a 60 Hz.
- El formato de la sesión crece (los macros se guardan); las de la 1.6 a la 1.9.2 se cargan.

## v1.9.2: medir contra lo real

- `tools/compare.py`: dos grabaciones de las mismas notas, lado a lado. Encuentra las notas solo (sirve para una
  toma tocada a mano) y dice por cada par el tono en cents, el nivel, el brillo, los armónicos 1 a 8, el ruido, el
  ataque y el decaimiento; marca lo que se separa y puede dibujar los espectros.
- `tests/scripts/ref.txt`: la toma de referencia (SYNTH, luego cada motor en C4 y C5), igual en el simulador y en
  el FM-1. `docs/GRABAR.md`: cómo grabarla con el SSL2 y Reaper, y la toma contra los chips de verdad.
- Sin cambios de sonido.

## v1.9.1: lo que pasaba después del chip

- **YM2149:** las tres salidas amarradas, como en el Atari ST y el MSX: una red de resistencias (el modelo de MAME,
  con los resistores medidos), no una suma. Tres canales arriba dan 1.89 veces uno; el acorde y los *digi-drums* se
  aprietan como en el ST.
- **YM2612:** la envolvente de la nota viaja dentro del chip como atenuación de los portadores, así que una nota que
  se apaga pasa por el DAC de 9 bits y su *ladder* como en la consola; después, el pasa-bajos del Mega Drive modelo
  1 (~3.9 kHz, el de Genesis Plus GX).
- **SPC700:** el S-DSP a sus 32 kHz (cada muestra calculada y sostenida), el eco a 32 kHz con el FIR en el orden del
  hardware y su redondeo, y el filtro de salida del SNES (dos polos a 16 kHz). El eco llega ahora a 512 ms.
- **PRINT:** los mismos filtros de salida, con el del Mega Drive corregido (antes ~6.4 kHz).
- `tests/chips_test.c`: la red del YM2149, los dos filtros y la atenuación del YM2612.
- Con ENGINE ND07, el sonido idéntico al de la 1.9.

## v1.9: 01 ENGINE sin repeticiones

- Cada cosa del chip en un solo lugar: el chip en K1, su consola arriba de la pantalla, sus perillas en A y B, su DAC
  en C, el driver en D. Fuera el nombre repetido en la pantalla, los cartuchos de chips y la etiqueta del motor en el
  driver.
- **PRINT ya no escoge chip:** imprime por el DAC del motor. Sus perillas son PRINT (la mezcla, 0 % = apagado), RATE
  y GRIT.
- **Con ND07 la página tiene dos juegos:** A, con la onda o el sample de 03 tal cual suena, y el driver (B). No quedan
  juegos vacíos.
- Las sesiones anteriores se cargan; un PRINT que estaba apagado sigue apagado. Sin cambios de sonido en las pruebas.

Lo anterior (v0.4 a v1.8) está en [docs/HISTORIA.md](docs/HISTORIA.md).
