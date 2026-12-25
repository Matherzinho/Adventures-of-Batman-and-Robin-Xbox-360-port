# The Adventures of Batman & Robin para Xbox 360

[Português](README.md) · [English](README.en.md) · **Español**

### [⬇️ Descargar el port para Xbox 360](../../releases/latest)

Gratis. Descarga `Batman360-Xbox360.zip` y sigue los pasos de [Cómo instalar](#cómo-instalar).

<p align="center"><img src="docs/img/caixa-es.png" alt="Caja de Xbox 360 con la carátula del port" width="300"></p>

Port no oficial de **The Adventures of Batman & Robin** (Sega Mega Drive, 1995) para Xbox 360 con RGH o JTAG. Hecho por
**Matherzin / Lil Matt** sobre [batmanrobin-pc](https://github.com/crabsmack/batmanrobin-pc), de crabsmack.

No es un emulador que ejecuta la ROM: el código del juego se reescribió en C y se compiló para el procesador de la 360. La ROM solo
aporta los gráficos, el sonido y los niveles.

| | |
|---|---|
| ![Pelea en una calle de Gotham, en 16:9](docs/img/rua.jpg) | ![Pelea encima de los camiones](docs/img/desfile.jpg) |
| ![Bosque de setas](docs/img/cogumelos.jpg) | ![Salón de las cartas](docs/img/cartas.jpg) |
| ![Jefe volador entre las nubes](docs/img/nave.jpg) | ![Fase del Sombrerero Loco](docs/img/chapeleiro.jpg) |

*Capturas hechas en una Xbox 360, con el contador de FPS activado.*

> [!IMPORTANT]
> El port **no incluye la ROM**. Necesitas tu propia copia del cartucho americano. El juego tiene **destellos y luces parpadeantes**.

## Canales

Vídeos y novedades: [Lil Matt](https://www.youtube.com/@LilMattGaming) (en inglés) · [Matherzin](https://www.youtube.com/@matherzin) (en portugués) ·
[próximos ports](https://port-goals.lilmatt.workers.dev/?lang=en) (en inglés)

## Qué ofrece el port

- **Panorámico de verdad.** El juego dibuja más allá de los bordes del 4:3. Puedes jugar en 16:9 extendido, en 16:9 con las reglas del
  original o en 4:3. Algunas pantallas hechas para 4:3 conservan los lados negros.
- **Sin límite de sprites**, así que los personajes no parpadean cuando la pantalla se llena.
- **Tres idiomas** en el menú y en los textos del juego: portugués de Brasil, inglés y español. Cambian al instante, y el logo también.
- **Partidas guardadas.** Cuatro espacios, uno automático y uno de guardado rápido, con miniatura. Al iniciar, el juego pregunta si
  quieres continuar donde lo dejaste.
- **Rebobinar** hasta 12 segundos manteniendo LT.
- **Imagen.** Estilos listos (nítido, TV de tubo, recreativa, LCD y suave) o ajuste manual: filtros, píxel cuadrado, escala entera,
  scanlines, máscara, curvatura y colores.
- **Sonido.** Volumen separado para la música y los efectos. La música tiene canales propios, y los efectos ya no cortan sus notas.
- **Dificultad ajustable.** Daño recibido de 0 a 200% y número de fichas, hasta infinitas. Por defecto es el juego original.
- **Reducir destellos.** Oscurece los destellos repentinos de toda la pantalla, para quien se molesta con las luces parpadeantes.
  Los reduce, pero no los elimina: **no es protección médica**.
- **Ajustes del juego.** Fase inicial, vidas (hasta infinitas), nivel del arma y qué le pasa cuando pierdes una vida.
- **Controles.** Puedes reasignar cada botón, con vibración, repetición automática y dos jugadores. El juego se pausa si se desconecta
  un mando.

| Selección de idioma | Menú |
|---|---|
| ![Pantalla de selección de idioma](docs/img/idioma.jpg) | ![Pestaña de vídeo del menú](docs/img/menu-es.jpg) |

*Las dos imágenes del menú se hicieron en un emulador.*

## Cómo instalar

**Necesitas:**

- una Xbox 360 con **RGH o JTAG** y Aurora (no funciona en una consola sin modificar);
- tu propia ROM **americana (USA)** del juego, de 2 MB. Las versiones europea y japonesa no sirven.

### 1. Descarga el port

En la página de [descarga](../../releases/latest), baja `Batman360-Xbox360.zip` y extráelo. Dentro hay una carpeta lista, `Batman360`.

### 2. Pon tu ROM

Copia la ROM dentro de la carpeta `Batman360`. El nombre no importa, siempre que termine en `.md`, `.bin`, `.gen` o `.smd`. Queda así:

```
Batman360\
├── batman360.xex      de la descarga
└── batman.md          tu ROM
```

### 3. Copia la carpeta a la consola

| Forma | Cómo hacerlo |
|---|---|
| **Memoria USB o disco externo** | Formatéalo en **FAT32**, copia la carpeta `Batman360` entera y conéctalo a la consola. Después cópiala al disco interno con el gestor de archivos de Aurora, o juega directamente desde él. |
| **Red (FTP)** | En el PC, abre [FileZilla](https://filezilla-project.org/). En **Host**, escribe la IP que muestra Aurora; el usuario y la contraseña por defecto de Aurora son `xboxftp`; puerto `21`. Arrastra la carpeta a `Hdd1`, por ejemplo a `Hdd1\Games`. |

### 4. Abre y juega

En Aurora, abre el gestor de archivos, entra en la carpeta y abre `batman360.xex`. Elige el idioma, pulsa **A** y listo.

Para que el juego aparezca en la biblioteca: **Start** > **Settings** > **Content** > **Manage Paths**, añade la carpeta donde guardas los
juegos y búscalos (**Scan**).

**Textos del juego en español (opcional):** el menú ya viene en español. Para los textos del juego, pon el parche de
[Traducciones Wave](https://traduccioneswave.blogspot.com) en la misma carpeta con el nombre `batman_es.ips`. No lo apliques a la ROM.

### Controles

| Xbox 360 | En el juego |
|---|---|
| Cruceta o stick izquierdo | Moverse |
| X / A / B | Botones A / B / C de Mega Drive |
| Start | Start (pausa) |
| **Back** | Abre el menú del port |
| Mantener **LT** | Rebobina |
| **RT + RB** | Guardado rápido |
| **RT + LB** | Carga el guardado rápido |

Todo se puede cambiar en la pestaña Controles. LT y RT pierden su atajo si usas esos gatillos como botones del juego.

### Si algo sale mal

| Qué pasa | Qué hacer |
|---|---|
| El juego avisa de que no encuentra la ROM | Comprueba que la ROM sea la americana ([cómo hacerlo](#comprobar-la-rom)) y que esté en la misma carpeta que el `.xex`. Las subcarpetas `rom` y `roms` también sirven |
| Los textos del juego no salen en español | El parche debe llamarse `batman_es.ips` y estar junto al `.xex` |
| No se guardan las opciones o las partidas | La carpeta debe permitir escritura y el disco necesita espacio libre |
| La imagen sale estirada o cortada | En la pestaña Vídeo del menú, cambia "Relación de aspecto" |
| Quieres volver a los valores por defecto | Borra `batman360.ini`. Las partidas están en `saves\` y no se ven afectadas |
| El juego se cierra o se bloquea | Abre una [issue](../../issues) con el archivo `batman360.log`, que está en la misma carpeta |

### Comprobar la ROM

El SHA-1 correcto es `1da4b3fc92a6572e70d748ebad346aeb291f89f3`. En Windows, abre PowerShell en la carpeta de la ROM y usa el nombre de tu archivo:

```powershell
Get-FileHash -Algorithm SHA1 "batman.md"
```

El Title ID del port es `42544D4E`: úsalo para aplicar la carátula en Aurora.

## Estado del port

- **Rendimiento:** la meta son 60 fps constantes. Los 23 puntos de inicio se midieron en una Xbox 360 durante cinco minutos cada uno, y
  no se perdió ninguna imagen durante el juego. El cuadro más lento está en la entrada de la última fase: 17,8 ms, con un límite de
  16,7 ms, sin repetir imagen en la TV. Las pantallas de carga mantienen la imagen unos cuadros. Con dos jugadores se midieron dos fases.
- **Falta comprobar:** una partida completa, del principio a los créditos, en la consola.

### Cómo se comprobó la fidelidad

La referencia es el [TAS de EZGames69](https://tasvideos.org/6248M), una grabación de controles que termina el juego entero.

- **En el proyecto base:** crabsmack usó el TAS para comparar la recompilación del juego con un emulador de referencia en sus **130.772
  cuadros**. El C escrito a mano se comparó después con esa recompilación. Los detalles están en
  [su repositorio](https://github.com/crabsmack/batmanrobin-pc).
- **En este port:** la misma grabación se reprodujo en el código de Xbox 360, en emulador y en 4:3. La memoria de vídeo siguió al
  original durante los primeros **5.114 cuadros**, con una diferencia aislada de un cuadro. Después las partidas se separan. El TAS
  depende de los retrasos de Mega Drive, que el port no tiene y que hubo que imitar para la comparación. Por lo tanto, el juego completo
  **no** se comprobó cuadro a cuadro en la 360.

## Cómo compilar

Usa Linux o WSL (probado en Debian).

**1. Herramientas**

```bash
sudo apt install build-essential bison flex texinfo libgmp-dev libmpfr-dev libmpc-dev \
    curl xz-utils patch python3 cmake ninja-build git
```

**2. xsdk.** Instálalo en `~/xsdk` con la
[guía oficial](https://github.com/xenosworks/xsdk/blob/main/docs/GETTING_STARTED.md), hasta la parte de glslang-xenon, y compílalo. La
versión usada aquí es la `2c4599b31066efcf67be099673287fbec786ef14`.

**3. El port**

```bash
git clone https://github.com/Matherzinho/Adventures-of-Batman-and-Robin-Xbox-360-port.git
cd Adventures-of-Batman-and-Robin-Xbox-360-port
./setup.sh    # descarga las versiones correctas del port de PC y del motor y aplica los parches
./build.sh    # genera ~/b360/build/batman360.xex
```

Para usar otras carpetas, define `B360` (trabajo) y `XSDK`. No hace falta la ROM para compilar.

| Carpeta | Contenido |
|---|---|
| `platform/xbox360/` | El código de Xbox 360: vídeo, filtros, menú, sonido, controles, partidas y shaders |
| `patches/` | Los cambios en el port de PC y en el motor |
| `tools/` | Generadores de la fuente y del arte del menú |
| `LICENSES/` | Las licencias de todo lo que usa el port |

## Carátulas

| Carátula en portugués | Carátula en inglés | Carátula en español |
|---|---|---|
| ![](docs/capas/capa-pt.jpg) | ![](docs/capas/capa-en.jpg) | ![](docs/capas/capa-es.jpg) |

Listas para imprimir. Haz clic para abrirlas en tamaño original.

## Créditos

**Port para Xbox 360:** Matherzin / Lil Matt, incluidos el menú, los filtros, la optimización, los textos en portugués de Brasil, el logo y
el arte del menú.

Este port solo existe gracias al trabajo de estas personas:

| Quién | Qué |
|---|---|
| **[crabsmack](https://github.com/crabsmack)** | [batmanrobin-pc](https://github.com/crabsmack/batmanrobin-pc), la base de todo: la descompilación, el port nativo, el panorámico y las mejoras |
| **[Matthew Stan (mstan)](https://github.com/mstan)** | [segagenesisrecomp](https://github.com/mstan/segagenesisrecomp), el recompilador y motor, y los núcleos m68k-recomp-core y z80-recomp-core |
| **[xenosworks](https://github.com/xenosworks) / Mena** | [xsdk](https://github.com/xenosworks/xsdk), el SDK que permite compilar para Xbox 360, y glslang-xenon |
| **[Aaron Giles](https://github.com/aaronsgiles)** | [ymfm](https://github.com/aaronsgiles/ymfm), el sonido del YM2612 |
| **[superzazu](https://github.com/superzazu)** | [z80](https://github.com/superzazu/z80), el procesador de sonido |
| **[Clownacy](https://github.com/Clownacy)** | [clowncommon](https://github.com/Clownacy/clowncommon) |
| **[Eduardo Bart](https://github.com/edubart)** | [minicoro](https://github.com/edubart/minicoro), el diseño de la fibra del juego |
| **EZGames69** y **[TASVideos](https://tasvideos.org/6248M)** | El TAS usado como referencia |
| **Traducciones Wave** | La traducción al español |
| **free60.org / libxenon** y **Xenia** | Código e investigación sobre Xbox 360 usados en xsdk |
| **Google** | La fuente Roboto |
| **Clockwork Tortoise** y **Sega** | El juego original de 1995 |

## Licencia y aviso legal

El código de Xbox 360 de este repositorio es [MIT](LICENSE). El motor usa la licencia
[PolyForm Noncommercial](LICENSES/segagenesisrecomp-PolyForm-Noncommercial-1.0.0.md), así que **el port no puede usarse con fines
comerciales**: no vendas el juego compilado ni consolas que lo lleven instalado. La lista completa está en
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Batman, Robin y todos los personajes pertenecen a DC Comics y Warner Bros. Este es un proyecto de fans, sin relación con Sega, Warner Bros.,
DC ni Clockwork Tortoise.
