/* Menu de console do Batman & Robin 360 (abre no Back): abas Geral, Salvar, Video, Audio, Jogo, Controles e Creditos.
 * PT-BR, EN e ES. D-pad/analogico navega, A/Direita muda, B/Back fecha, LB/RB trocam de aba, X restaura o item,
 * Y (segurado) mostra a imagem sem o menu. Desenha com o lote 2D de b360_ui.cpp por cima do quadro do jogo. */
#include <stdio.h>
#include <string.h>

#include "b360.h"
#include "b360_save.h"
#include "b360_ui.h"
#include <time.h>

#define PAD_UP 0x0001
#define PAD_DOWN 0x0002
#define PAD_LEFT 0x0004
#define PAD_RIGHT 0x0008
#define PAD_START 0x0010
#define PAD_BACK 0x0020
#define PAD_LB 0x0100
#define PAD_RB 0x0200
#define PAD_A 0x1000
#define PAD_B 0x2000
#define PAD_X 0x4000
#define PAD_Y 0x8000

extern "C" int b360_stage_count(void);
extern volatile uint16_t g_pad_live[2];

/* ======================================================================== textos */
#define TEXTS \
  X(T_TITLE, "BATMAN & ROBIN", "BATMAN & ROBIN", "BATMAN & ROBIN") \
  X(T_SUB, "Mega Drive para Xbox 360", "Mega Drive on Xbox 360", "Mega Drive en Xbox 360") \
  X(T_BYLINE, "Port por Matherzin / Lil Matt", "Port by Matherzin / Lil Matt", "Port por Matherzin / Lil Matt") \
  X(T_TAB_GENERAL, "Geral", "General", "General") \
  X(T_TAB_VIDEO, "Vídeo", "Video", "Vídeo") \
  X(T_TAB_AUDIO, "Áudio", "Audio", "Audio") \
  X(T_TAB_GAME, "Jogo", "Game", "Juego") \
  X(T_TAB_CONTROLS, "Controles", "Controls", "Controles") \
  X(T_TAB_CREDITS, "Créditos", "Credits", "Créditos") \
  /* geral */ \
  X(T_MENU_LANG, "Idioma", "Language", "Idioma") \
  X(T_MENU_LANG_D, "Idioma do menu. Os textos do jogo acompanham, e tudo muda na hora: não precisa reiniciar.", "Menu language. The game text follows it and everything changes at once: no restart needed.", "Idioma del menú. Los textos del juego lo siguen y todo cambia al instante: no hace falta reiniciar.") \
  X(T_GAME_LANG, "Textos do jogo", "Game text", "Textos del juego") \
  X(T_GAME_LANG_D, "Português do Brasil, inglês original do cartucho ou espanhol (Traducciones Wave, com batman_es.ips ao lado do jogo). Muda na hora.", "Brazilian Portuguese, the cartridge's original English, or Spanish (Traducciones Wave, with batman_es.ips beside the game). Changes at once.", "Portugués de Brasil, inglés original del cartucho o español (Traducciones Wave, con batman_es.ips junto al juego). Cambia al instante.") \
  X(T_GL_ORIG, "Inglês (original)", "English (original)", "Inglés (original)") \
  X(T_GL_ES, "Espanhol (Wave)", "Spanish (Wave)", "Español (Wave)") \
  X(T_GL_PT, "Português (Brasil)", "Portuguese (Brazil)", "Portugués (Brasil)") \
  X(T_TAB_SAVE, "Salvar", "Saves", "Guardar") \
  X(T_SV_HEAD, "O automático guarda o jogo a cada trecho novo e ao abrir este menu. O rápido funciona sem parar de jogar: segure RT e aperte RB para salvar ou LB para carregar.", "The automatic one keeps the game at every new section and when you open this menu. The quick one works while you play: hold RT and press RB to save or LB to load.", "El automático guarda el juego en cada tramo nuevo y al abrir este menú. El rápido funciona sin dejar de jugar: mantén RT y pulsa RB para guardar o LB para cargar.") \
  X(T_SV_AUTO, "Automático", "Automatic", "Automático") \
  X(T_SV_QUICK, "Rápido", "Quick", "Rápido") \
  X(T_SV_NOQUICK, "Nenhum save rápido ainda: segure RT e aperte RB.", "No quick save yet: hold RT and press RB.", "Aún no hay guardado rápido: mantén RT y pulsa RB.") \
  X(T_SV_SLOT, "Espaço", "Slot", "Espacio") \
  X(T_SV_EMPTY, "Vazio", "Empty", "Vacío") \
  X(T_SV_OLD, "de outra versão", "from another version", "de otra versión") \
  X(T_SV_TITLE, "Fora de fase", "Outside a stage", "Fuera de fase") \
  X(T_SV_SAVED, "Jogo salvo.", "Game saved.", "Juego guardado.") \
  X(T_SV_SAVEFAIL, "Não foi possível salvar. Confira o espaço livre no HD.", "Could not save. Check the free space on the drive.", "No se pudo guardar. Revisa el espacio libre del disco.") \
  X(T_SV_LOADED, "Jogo carregado.", "Game loaded.", "Juego cargado.") \
  X(T_SV_LOADFAIL, "Este jogo salvo não pôde ser carregado.", "This saved game could not be loaded.", "Esta partida no se pudo cargar.") \
  X(T_SV_NOTNOW, "Só dá para salvar durante uma fase.", "You can only save during a stage.", "Solo se puede guardar durante una fase.") \
  X(T_SV_OLDSET, "O próximo jogo novo começa neste trecho.", "The next new game starts at this section.", "La próxima partida nueva empieza en este tramo.") \
  X(T_CONFIRM_LOAD, "Carregar este jogo?", "Load this game?", "¿Cargar esta partida?") \
  X(T_CONFIRM_LOAD_D, "O que você jogou desde o último salvamento se perde.", "What you played since the last save is lost.", "Lo jugado desde el último guardado se pierde.") \
  X(T_CONFIRM_OVER, "Salvar por cima deste espaço?", "Save over this slot?", "¿Guardar encima de este espacio?") \
  X(T_CONFIRM_OVER_D, "O jogo que está nele é substituído.", "The game in it is replaced.", "La partida que contiene se reemplaza.") \
  X(T_CONFIRM_NEED, "Reiniciar o jogo agora?", "Restart the game now?", "¿Reiniciar el juego ahora?") \
  X(T_CONFIRM_NEED_D, "Esta opção só vale depois de reiniciar, e a partida em andamento termina. Se escolher Não, ela vale na próxima vez.", "This option only applies after a restart, which ends the current game. If you choose No, it applies next time.", "Esta opción solo se aplica al reiniciar, y la partida en curso termina. Si eliges No, se aplica la próxima vez.") \
  X(T_NEXT_TIME, "Vale na próxima vez que o jogo abrir.", "It applies the next time the game starts.", "Se aplica la próxima vez que se abra el juego.") \
  X(T_CONFIRM_RESTART_D, "O jogo volta ao logotipo da Sega. A partida em andamento fica no salvamento automático.", "The game goes back to the Sega logo. The current game is kept in the automatic save.", "El juego vuelve al logo de Sega. La partida en curso queda en el guardado automático.") \
  X(T_CONFIRM_QUIT_D, "A partida em andamento fica salva: da próxima vez é só escolher Continuar.", "The current game is saved: next time just choose Continue.", "La partida en curso queda guardada: la próxima vez solo elige Continuar.") \
  X(T_CONT_ASK, "Continuar de onde parou?", "Continue where you left off?", "¿Continuar donde lo dejaste?") \
  X(T_CONT_YES, "Continuar", "Continue", "Continuar") \
  X(T_CONT_STAGE, "Começar deste trecho", "Start from this section", "Empezar en este tramo") \
  X(T_CONT_NEW, "Começar do início", "Start from the beginning", "Empezar desde el principio") \
  X(T_CONT_OLD, "Este jogo foi salvo por outra versão do port: dá para começar do mesmo trecho.", "This game was saved by another version of the port: you can start from the same section.", "Esta partida se guardó con otra versión del port: se puede empezar en el mismo tramo.") \
  X(T_LANG_SUB, "Menu e textos do jogo em português do Brasil", "Menu in English, game text as on the cartridge", "Menú en español; textos del juego con batman_es.ips") \
  X(T_STYLE, "Estilo de imagem", "Picture style", "Estilo de imagen") \
  X(T_STYLE_D, "Ajustes prontos de filtro e efeito de tela. Mexer nas opções abaixo vira Personalizado.", "Ready-made filter and screen effect settings. Changing the options below makes it Custom.", "Ajustes listos de filtro y efecto de pantalla. Cambiar las opciones de abajo lo vuelve Personalizado.") \
  X(T_ST_SHARP, "Nítido (padrão)", "Crisp (default)", "Nítido (por defecto)") \
  X(T_ST_TUBE, "TV de tubo", "Tube TV", "TV de tubo") \
  X(T_ST_ARCADE, "Monitor de fliperama", "Arcade monitor", "Monitor de arcade") \
  X(T_ST_LCD, "LCD portátil", "Handheld LCD", "LCD portátil") \
  X(T_ST_SOFT, "Suave", "Soft", "Suave") \
  X(T_ST_CUSTOM, "Personalizado", "Custom", "Personalizado") \
  X(T_VMUSIC, "Volume da música", "Music volume", "Volumen de la música") \
  X(T_VSFX, "Volume dos efeitos", "Effects volume", "Volumen de los efectos") \
  X(T_VSPLIT_D, "Vale com as vozes de música separadas ligadas (a música tem chips só dela).", "Works with separate music voices on (the music has chips of its own).", "Funciona con las voces de música separadas activadas (la música tiene sus propios chips).") \
  X(T_AUTOSAVE, "Salvar automaticamente", "Autosave", "Guardado automático") \
  X(T_AUTOSAVE_D, "Guarda o jogo a cada trecho novo e ao abrir o menu. Ao ligar o jogo, você pode continuar de onde parou.", "Keeps the game at every new section and when the menu opens, so you can continue where you left off.", "Guarda el juego en cada tramo nuevo y al abrir el menú. Al iniciar el juego puedes continuar donde lo dejaste.") \
  X(T_REWIND, "Rebobinar (segure LT)", "Rewind (hold LT)", "Rebobinar (mantén LT)") \
  X(T_REWIND_D, "Errou? Segure o gatilho esquerdo para voltar até 12 segundos e solte para continuar dali.", "Made a mistake? Hold the left trigger to go back up to 12 seconds, and let go to play on from there.", "¿Un error? Mantén el gatillo izquierdo para volver hasta 12 segundos y suéltalo para seguir desde ahí.") \
  X(T_REWINDING, "Rebobinando", "Rewinding", "Rebobinando") \
  X(T_RUMBLE, "Vibração", "Vibration", "Vibración") \
  X(T_RUMBLE_D, "O controle vibra quando o seu personagem leva dano ou perde uma vida.", "The controller shakes when your character takes damage or loses a life.", "El mando vibra cuando tu personaje recibe daño o pierde una vida.") \
  X(T_TURBO, "Botão com repetição", "Autofire button", "Botón con repetición") \
  X(T_TURBO_D, "Segurar este botão do Mega Drive passa a contar como vários apertos seguidos. Carregar a arma segurando o botão deixa de funcionar nele.", "Holding this Mega Drive button counts as many quick presses. Charging the weapon by holding no longer works on it.", "Mantener este botón del Mega Drive cuenta como varias pulsaciones seguidas. Cargar el arma manteniéndolo deja de funcionar en él.") \
  X(T_HINT_CHOOSE, "Escolher", "Choose", "Elegir") \
  X(T_HINT_LOAD, "Carregar", "Load", "Cargar") \
  X(T_HINT_SAVE, "Salvar aqui", "Save here", "Guardar aquí") \
  X(T_RESUME, "Voltar ao jogo", "Back to the game", "Volver al juego") \
  X(T_RESUME_D, "Fecha o menu e continua de onde parou.", "Closes the menu and continues where you stopped.", "Cierra el menú y continúa donde lo dejaste.") \
  X(T_RESTART, "Reiniciar o jogo", "Restart the game", "Reiniciar el juego") \
  X(T_RESTART_D, "Recomeça do logotipo da Sega. Use depois de mudar o ponto de partida.", "Starts over from the Sega logo. Use it after changing the start stage.", "Vuelve al logo de Sega. Úsalo tras cambiar la fase inicial.") \
  X(T_DEFAULTS, "Restaurar padrões", "Restore defaults", "Restaurar valores") \
  X(T_DEFAULTS_D, "Volta todas as opções ao ajuste de fábrica (widescreen, sem limite de sprites...).", "Puts every option back to factory settings (widescreen, no sprite limit...).", "Devuelve todas las opciones a los valores de fábrica (panorámico, sin límite de sprites...).") \
  X(T_QUIT, "Sair para o painel", "Quit to dashboard", "Salir al panel") \
  X(T_QUIT_D, "Fecha o jogo e volta para o painel do Xbox 360.", "Closes the game and returns to the Xbox 360 dashboard.", "Cierra el juego y vuelve al panel de Xbox 360.") \
  X(T_STATUS, "Estado", "Status", "Estado") \
  X(T_STATUS_D, "Quadros por segundo do jogo e do vídeo, e a situação da emulação.", "Game and display frame rates and the state of the machine.", "Cuadros por segundo del juego y del vídeo, y estado de la máquina.") \
  /* video */ \
  X(T_ASPECT, "Proporção da tela", "Screen aspect", "Relación de aspecto") \
  X(T_ASPECT_D, "Como a imagem ocupa a TV. Automático usa 4:3 no modo original e 16:9 com widescreen. Pixel quadrado mostra cada pixel do jogo como um quadrado perfeito.", "How the picture fills the TV. Auto uses 4:3 in original mode and 16:9 with widescreen. Square pixel shows every game pixel as a perfect square.", "Cómo ocupa la imagen la TV. Auto usa 4:3 en modo original y 16:9 con panorámico. Píxel cuadrado muestra cada píxel del juego como un cuadrado perfecto.") \
  X(T_AS_AUTO, "Automático", "Auto", "Automático") \
  X(T_AS_43, "4:3 (barras laterais)", "4:3 (pillarbox)", "4:3 (barras laterales)") \
  X(T_AS_169, "16:9 (tela cheia)", "16:9 (full screen)", "16:9 (pantalla completa)") \
  X(T_AS_SQUARE, "Pixel quadrado", "Square pixel", "Píxel cuadrado") \
  X(T_WS, "Widescreen do jogo", "Game widescreen", "Panorámico del juego") \
  X(T_WS_D, "16:9: o jogo joga igual, com as laterais desenhadas a partir da fase. 16:9 jogável: inimigos e objetos ativam em toda a vista e os jogadores andam pelas laterais.", "16:9: the game plays exactly as in 4:3, side margins drawn from the level. 16:9 gameplay: enemies and objects activate across the wide view and players can walk into the margins.", "16:9: el juego se juega igual, con los lados dibujados desde el nivel. 16:9 jugable: enemigos y objetos se activan en toda la vista y los jugadores pueden entrar en los lados.") \
  X(T_WS_OFF, "Desligado (4:3 do cartucho)", "Off (cartridge 4:3)", "Desactivado (4:3 original)") \
  X(T_WS_169, "16:9", "16:9", "16:9") \
  X(T_WS_GP, "16:9 jogável (estendido)", "16:9 gameplay (extended)", "16:9 jugable (extendido)") \
  X(T_FILTER, "Filtro de imagem", "Image filter", "Filtro de imagen") \
  X(T_FILTER_D, "Sharp bilinear: pixels nítidos com bordas suaves. Bilinear: suave. Nearest: pixels crus.", "Sharp bilinear: crisp pixels with soft edges. Bilinear: smooth. Nearest: raw pixels.", "Sharp bilinear: píxeles nítidos con bordes suaves. Bilinear: suave. Nearest: píxeles crudos.") \
  X(T_F_SHARP, "Sharp bilinear", "Sharp bilinear", "Sharp bilinear") \
  X(T_F_BILINEAR, "Bilinear (suave)", "Bilinear (smooth)", "Bilinear (suave)") \
  X(T_F_NEAREST, "Nearest neighbor", "Nearest neighbor", "Nearest neighbor") \
  X(T_INTSCALE, "Escala inteira", "Integer scaling", "Escala entera") \
  X(T_INTSCALE_D, "Aumenta a imagem só por múltiplos inteiros do pixel do jogo (barras pretas em volta): sem pixels de tamanhos diferentes nem tremulação.", "Scales the picture only by whole multiples of the game pixel (black borders around): no uneven pixel sizes or shimmering.", "Amplía la imagen solo por múltiplos enteros del píxel del juego (bordes negros alrededor): sin píxeles de distinto tamaño ni parpadeo.") \
  X(T_CRT, "Efeito de tela (CRT)", "Screen effect (CRT)", "Efecto de pantalla (CRT)") \
  X(T_CRT_D, "Simula uma TV de tubo ou LCD: scanlines, máscara de fósforo slot, aperture grille ou grade LCD.", "Simulates a tube TV or LCD: scanlines, slot phosphor mask, aperture grille or LCD grid.", "Simula una TV de tubo o LCD: scanlines, máscara de fósforo slot, aperture grille o rejilla LCD.") \
  X(T_C_OFF, "Desligado", "Off", "Desactivado") \
  X(T_C_SCAN, "Scanlines", "Scanlines", "Scanlines") \
  X(T_C_SLOT, "Slot mask", "Slot mask", "Slot mask") \
  X(T_C_APERT, "Aperture grille", "Aperture grille", "Aperture grille") \
  X(T_C_LCD, "Grade LCD", "LCD grid", "Rejilla LCD") \
  X(T_SCAN, "Força das scanlines", "Scanline strength", "Fuerza de las scanlines") \
  X(T_SCAN_D, "Quão escuras ficam as linhas entre as linhas do jogo.", "How dark the gaps between game lines get.", "Cuánto se oscurecen los espacios entre líneas.") \
  X(T_MASK, "Máscara / brilho do fósforo", "Mask / phosphor glow", "Máscara / brillo del fósforo") \
  X(T_MASK_D, "Intensidade da máscara de fósforo (slot, aperture) ou do brilho da grade LCD.", "Strength of the phosphor mask (slot, aperture) or the LCD grid glow.", "Intensidad de la máscara de fósforo (slot, aperture) o del brillo de la rejilla LCD.") \
  X(T_CURV, "Curvatura da tela", "Screen curvature", "Curvatura de pantalla") \
  X(T_CURV_D, "Arredonda a imagem como um tubo de vidro e escurece os cantos.", "Rounds the picture like a glass tube and darkens the corners.", "Redondea la imagen como un tubo de vidrio y oscurece las esquinas.") \
  X(T_OVERSCAN, "Overscan (linhas cortadas)", "Overscan (lines cropped)", "Overscan (líneas recortadas)") \
  X(T_OVERSCAN_D, "Corta linhas do topo e da base, como TVs de tubo faziam.", "Crops lines from the top and bottom, as tube TVs did.", "Recorta líneas arriba y abajo, como hacían las TV de tubo.") \
  X(T_SAT, "Saturação", "Saturation", "Saturación") \
  X(T_SAT_D, "Intensidade das cores. 100% é o original.", "Colour intensity. 100% is the original.", "Intensidad del color. 100% es el original.") \
  X(T_BRIGHT, "Brilho", "Brightness", "Brillo") \
  X(T_BRIGHT_D, "Clareia ou escurece a imagem toda.", "Lightens or darkens the whole picture.", "Aclara u oscurece toda la imagen.") \
  X(T_CONTRAST, "Contraste", "Contrast", "Contraste") \
  X(T_CONTRAST_D, "Diferença entre claros e escuros.", "Difference between lights and darks.", "Diferencia entre claros y oscuros.") \
  X(T_FPS, "Mostrar FPS", "Show FPS", "Mostrar FPS") \
  X(T_FPS_D, "Contador de quadros por segundo no canto da tela.", "Frames-per-second counter in the corner.", "Contador de cuadros por segundo en la esquina.") \
  X(T_MENUART, "Fundos ilustrados", "Illustrated backgrounds", "Fondos ilustrados") \
  X(T_MENUART_D, "Uma arte de cada fase atrás do menu. A aba Vídeo sempre mostra o jogo, para você ver o que muda.", "Art for each stage behind the menu. The Video tab always shows the game, so you can see what changes.", "Un arte de cada fase detrás del menú. La pestaña Vídeo siempre muestra el juego, para ver qué cambia.") \
  X(T_BORDERS, "Bordas ilustradas", "Illustrated borders", "Bordes ilustrados") \
  X(T_BORDERS_D, "Arte no lugar das barras pretas quando a imagem não enche a tela (4:3, escala inteira).", "Art instead of black bars when the picture doesn't fill the screen (4:3, integer scaling).", "Arte en lugar de las barras negras cuando la imagen no llena la pantalla (4:3, escala entera).") \
  /* audio */ \
  X(T_VOLUME, "Volume geral", "Master volume", "Volumen general") \
  X(T_VOLUME_D, "Volume de toda a música e dos efeitos.", "Volume of all music and effects.", "Volumen de toda la música y los efectos.") \
  X(T_MVOICES, "Vozes de música separadas", "Separate music voices", "Voces de música separadas") \
  X(T_MVOICES_D, "Música em chips próprios: os efeitos não cortam as notas. Desligado = chips compartilhados, como no cartucho.", "Music on its own chips: effects no longer cut notes. Off = shared chips, as on the cartridge.", "Música en chips propios: los efectos no cortan notas. Desactivado = chips compartidos, como en el cartucho.") \
  X(T_LADDER, "Efeito ladder do YM2612", "YM2612 ladder effect", "Efecto ladder del YM2612") \
  X(T_LADDER_D, "A distorção do chip FM do cartucho. Desligado usa um chip sem ladder.", "The cartridge's FM chip distortion. Off uses a ladder-free chip.", "La distorsión del chip FM del cartucho. Desactivado usa un chip sin ladder.") \
  X(T_FMFILTER, "Filtro passa-baixa FM", "FM low-pass filter", "Filtro paso bajo FM") \
  X(T_FMFILTER_D, "Saída FM mais limpa e abafada que a do cartucho.", "A cleaner, softer FM output than the cartridge's.", "Salida FM más limpia y suave que la del cartucho.") \
  X(T_PSGVOL, "Volume do PSG (ondas quadradas)", "PSG volume (square waves)", "Volumen del PSG (ondas cuadradas)") \
  X(T_PSGVOL_D, "Balanço entre o chip PSG (SN76489) e o FM. 100% é o ajuste padrão do port.", "Balance between the PSG chip (SN76489) and FM. 100% is the port's default.", "Balance entre el chip PSG (SN76489) y el FM. 100% es el valor por defecto del port.") \
  /* jogo */ \
  X(T_SPRITES, "Sem limite de sprites", "No sprite limit", "Sin límite de sprites") \
  X(T_SPRITES_D, "Acaba com o pisca-pisca: sem limite por linha e sem o teto de 80 sprites. Desligado = o flicker do cartucho.", "Ends the flicker: no per-line limit and no 80-sprite cap. Off = the cartridge's flicker.", "Acaba con el parpadeo: sin límite por línea ni tope de 80 sprites. Desactivado = el parpadeo del cartucho.") \
  X(T_WLEVEL, "Nível de arma inicial", "Starting weapon level", "Nivel de arma inicial") \
  X(T_WLEVEL_D, "Nível de arma com que cada jogador começa (0 = o do cartucho; muda o jogo).", "Weapon level every player starts with (0 = the cartridge's; changes the game).", "Nivel de arma con el que empieza cada jugador (0 = el del cartucho; cambia el juego).") \
  X(T_LIVES, "Vidas iniciais", "Starting lives", "Vidas iniciales") \
  X(T_LIVES_D, "Vidas de cada jogador no começo. Infinitas: perder uma vida ainda repõe a energia, mas o contador não cai.", "Lives each player starts with. Infinite: losing a life still refills health but the counter never drops.", "Vidas de cada jugador al empezar. Infinitas: perder una vida repone la salud pero el contador no baja.") \
  X(T_LIVES_ORIG, "Original (2)", "Original (2)", "Original (2)") \
  X(T_LIVES_INF, "Infinitas", "Infinite", "Infinitas") \
  X(T_WLOSS, "Arma ao perder uma vida", "Weapon on losing a life", "Arma al perder una vida") \
  X(T_WLOSS_D, "Metade: o nível cai pela metade (original). Um: cai um nível. Mantém: não perde nada.", "Half: level is halved (original). One: drops one level. Keep: loses nothing.", "Mitad: el nivel se reduce a la mitad (original). Uno: baja un nivel. Mantener: no pierde nada.") \
  X(T_WL_HALF, "Metade (original)", "Half (original)", "Mitad (original)") \
  X(T_WL_ONE, "Um nível", "One level", "Un nivel") \
  X(T_WL_NONE, "Mantém", "Keep", "Mantener") \
  X(T_DAMAGE, "Dano recebido", "Damage taken", "Daño recibido") \
  X(T_DAMAGE_D, "Quanta energia cada golpe tira de você. 100% é o jogo original; vale na hora.", "How much energy each hit takes from you. 100% is the original game; applies right away.", "Cuánta energía te quita cada golpe. 100% es el juego original; se aplica al momento.") \
  X(T_DMG_ORIG, "100% (original)", "100% (original)", "100% (original)") \
  X(T_DMG_NONE, "Nenhum", "None", "Ninguno") \
  X(T_CREDITS_N, "Fichas (continuar)", "Credits (continues)", "Fichas (continuar)") \
  X(T_CREDITS_ND, "Quantas vezes dá para continuar depois do fim de jogo. O número vale no próximo jogo novo; infinitas vale na hora.", "How many times you can continue after game over. The number applies to the next new game; infinite applies right away.", "Cuántas veces puedes continuar tras el fin del juego. El número vale en el próximo juego nuevo; infinitas vale al momento.") \
  X(T_CRED_ORIG, "6 (original)", "6 (original)", "6 (original)") \
  X(T_CRED_INF, "Infinitas", "Infinite", "Infinitas") \
  X(T_FLASH, "Reduzir clarões", "Reduce flashes", "Reducir destellos") \
  X(T_FLASH_D, "Escurece os clarões repentinos da tela toda. Diminui, mas não elimina, as luzes piscando: não é proteção médica.", "Dims sudden full-screen flashes. It lessens flickering light but does not remove it: this is not medical protection.", "Oscurece los destellos repentinos de toda la pantalla. Reduce, pero no elimina, las luces parpadeantes: no es protección médica.") \
  X(T_FL_SOFT, "Suave", "Mild", "Suave") \
  X(T_FL_STRONG, "Forte", "Strong", "Fuerte") \
  X(T_START, "Fase inicial (novo jogo)", "Start stage (new game)", "Fase inicial (juego nuevo)") \
  X(T_START_D, "Todo jogo novo começa nesta fase ou trecho, depois da escolha de personagem. Reinicie o jogo para valer na hora.", "Every new game starts at this stage or section, after player select. Restart the game to apply it right now.", "Cada juego nuevo empieza en esta fase o tramo, tras elegir personaje. Reinicia el juego para aplicarlo ya.") \
  X(T_START_BEGIN, "Início (padrão)", "Beginning (default)", "Inicio (por defecto)") \
  X(T_SIXBTN, "Controle de 6 botões", "6-button pad", "Mando de 6 botones") \
  X(T_SIXBTN_D, "Liga X, Y, Z e Mode do Mega Drive. O jogo usa só 3 botões; deixe desligado para o comportamento do cartucho.", "Enables X, Y, Z and Mode of the Mega Drive. The game only uses 3 buttons; keep off for cartridge behaviour.", "Activa X, Y, Z y Mode del Mega Drive. El juego solo usa 3 botones; déjalo desactivado para el comportamiento original.") \
  /* controles */ \
  X(T_CTRL_NOTE, "Mapa dos botões do Mega Drive", "Mega Drive button map", "Mapa de botones del Mega Drive") \
  X(T_MAP_A, "Botão A", "Button A", "Botón A") \
  X(T_MAP_B, "Botão B", "Button B", "Botón B") \
  X(T_MAP_C, "Botão C", "Button C", "Botón C") \
  X(T_MAP_START, "Start", "Start", "Start") \
  X(T_MAP_X, "Botão X (6 botões)", "Button X (6-button)", "Botón X (6 botones)") \
  X(T_MAP_Y, "Botão Y (6 botões)", "Button Y (6-button)", "Botón Y (6 botones)") \
  X(T_MAP_Z, "Botão Z (6 botões)", "Button Z (6-button)", "Botón Z (6 botones)") \
  X(T_MAP_MODE, "Mode (6 botões)", "Mode (6-button)", "Mode (6 botones)") \
  X(T_MAP_D, "Escolha qual botão do Xbox faz este botão do Mega Drive. Back abre sempre o menu.", "Pick which Xbox button acts as this Mega Drive button. Back always opens the menu.", "Elige qué botón de Xbox hace de este botón del Mega Drive. Back siempre abre el menú.") \
  X(T_DEADZONE, "Zona morta do analógico", "Stick deadzone", "Zona muerta del stick") \
  X(T_DEADZONE_D, "O analógico esquerdo também move o personagem. Aumente se ele mexer sozinho.", "The left stick also moves the character. Raise it if it drifts.", "El stick izquierdo también mueve al personaje. Súbelo si se mueve solo.") \
  X(T_SWAP, "Trocar jogadores 1 e 2", "Swap players 1 and 2", "Intercambiar jugadores 1 y 2") \
  X(T_SWAP_D, "O controle 1 passa a mover o jogador 2 e vice-versa.", "Controller 1 drives player 2 and the other way round.", "El mando 1 controla al jugador 2 y viceversa.") \
  X(T_B_A, "A", "A", "A") \
  X(T_B_B, "B", "B", "B") \
  X(T_B_X, "X", "X", "X") \
  X(T_B_Y, "Y", "Y", "Y") \
  X(T_B_LB, "LB", "LB", "LB") \
  X(T_B_RB, "RB", "RB", "RB") \
  X(T_B_LT, "LT", "LT", "LT") \
  X(T_B_RT, "RT", "RT", "RT") \
  X(T_B_START, "Start", "Start", "Start") \
  X(T_B_NONE, "Nenhum", "None", "Ninguno") \
  /* comuns */ \
  X(T_ON, "Ligado", "On", "Activado") \
  X(T_OFF, "Desligado", "Off", "Desactivado") \
  X(T_HINT_CHANGE, "Alterar", "Change", "Cambiar") \
  X(T_HINT_CLOSE, "Fechar", "Close", "Cerrar") \
  X(T_HINT_TAB, "Abas", "Tabs", "Pestañas") \
  X(T_HINT_RESET, "Padrão", "Default", "Valor") \
  X(T_HINT_PEEK, "Ver imagem", "Peek", "Ver imagen") \
  X(T_HINT_OK, "Confirmar", "Confirm", "Confirmar") \
  X(T_HINT_BACK, "Voltar", "Back", "Volver") \
  X(T_YES, "Sim", "Yes", "Sí") \
  X(T_NO, "Não", "No", "No") \
  X(T_DEFAULTED, "Padrões restaurados.", "Defaults restored.", "Valores restaurados.") \
  X(T_RESTARTING, "Reiniciando...", "Restarting...", "Reiniciando...") \
  X(T_PAD_LOST, "Controle desconectado. Jogo em pausa.", "Controller disconnected. Game paused.", "Mando desconectado. Juego en pausa.") \
  X(T_NOROM, "ROM não encontrada", "ROM not found", "ROM no encontrada") \
  X(T_NOROM_D, "Coloque a ROM americana de The Adventures of Batman & Robin (Mega Drive, 2 MB, .md, .bin, .gen ou .smd) na mesma pasta do jogo e abra de novo. Outras versões não funcionam.", "Put the USA ROM of The Adventures of Batman & Robin (Genesis, 2 MB, .md, .bin, .gen or .smd) in the game's folder and start again. Other versions do not work.", "Pon la ROM estadounidense de The Adventures of Batman & Robin (Mega Drive, 2 MB, .md, .bin, .gen o .smd) en la carpeta del juego y ábrelo de nuevo. Otras versiones no funcionan.") \
  X(T_STOPPED, "O jogo parou", "The game stopped", "El juego se detuvo") \
  X(T_STOPPED_D, "Algo deu errado. Aperte Back e escolha Reiniciar o jogo.", "Something went wrong. Press Back and choose Restart the game.", "Algo salió mal. Pulsa Back y elige Reiniciar el juego.") \
  X(T_NO_IPS, "batman_es.ips não encontrado ao lado do jogo.", "batman_es.ips not found beside the game.", "No se encontró batman_es.ips junto al juego.") \
  X(T_CONFIRM_RESTART, "Reiniciar o jogo agora?", "Restart the game now?", "¿Reiniciar el juego ahora?") \
  X(T_CONFIRM_DEFAULTS, "Restaurar todas as opções ao padrão?", "Restore every option to its default?", "¿Restaurar todas las opciones a su valor por defecto?") \
  X(T_CONFIRM_QUIT, "Sair para o painel do Xbox 360?", "Quit to the Xbox 360 dashboard?", "¿Salir al panel de Xbox 360?") \
  X(T_NEEDS_RESTART_TAG, "(reinicia)", "(restarts)", "(reinicia)") \
  X(T_ENTER_PLAYER, "Jogador", "Player", "Jugador") \
  /* creditos */ \
  X(T_CR_PORT, "Port para Xbox 360", "Xbox 360 port", "Port para Xbox 360") \
  X(T_CR_PORT1, "Matherzin / Lil Matt", "Matherzin / Lil Matt", "Matherzin / Lil Matt") \
  X(T_CR_PORT2, "Camada Xbox 360 (xsdk), vídeo Xenos, filtros e CRT, menu, áudio, big-endian e ajustes", "Xbox 360 layer (xsdk), Xenos video, filters and CRT, menu, audio, big-endian work and tuning", "Capa Xbox 360 (xsdk), vídeo Xenos, filtros y CRT, menú, audio, big-endian y ajustes") \
  X(T_CR_ART, "Arte do menu", "Menu art", "Arte del menú") \
  X(T_CR_ART2, "Logo em vetor e fundos de cada fase", "Vector logo and the backgrounds for each stage", "Logo vectorial y fondos de cada fase") \
  X(T_CR_PCPORT, "Port nativo para PC (base deste port)", "Native PC port (this port's base)", "Port nativo para PC (base de este port)") \
  X(T_CR_PCPORT1, "crabsmack — batmanrobin-pc", "crabsmack — batmanrobin-pc", "crabsmack — batmanrobin-pc") \
  X(T_CR_PCPORT2, "A recompilação estática, o código C do jogo e todas as opções de melhoria vêm do trabalho dele.", "The static recompilation, the game's C code and every enhancement option come from this work.", "La recompilación estática, el código C del juego y todas las opciones de mejora vienen de este trabajo.") \
  X(T_CR_ENGINE, "Recompilador e motor", "Recompiler and engine", "Recompilador y motor") \
  X(T_CR_ENGINE1, "Matthew Stan (mstan) — segagenesisrecomp, m68k-recomp-core, z80-recomp-core", "Matthew Stan (mstan) — segagenesisrecomp, m68k-recomp-core, z80-recomp-core", "Matthew Stan (mstan) — segagenesisrecomp, m68k-recomp-core, z80-recomp-core") \
  X(T_CR_ENGINE2, "crabsmack — fork do segagenesisrecomp. Licença PolyForm Noncommercial: uso não comercial.", "crabsmack — segagenesisrecomp fork. PolyForm Noncommercial licence: non-commercial use only.", "crabsmack — fork de segagenesisrecomp. Licencia PolyForm Noncommercial: solo uso no comercial.") \
  X(T_CR_LIBS, "Bibliotecas", "Libraries", "Bibliotecas") \
  X(T_CR_LIBS1, "Aaron Giles — ymfm (YM2612)    superzazu — z80 (CPU de som)", "Aaron Giles — ymfm (YM2612)    superzazu — z80 (sound CPU)", "Aaron Giles — ymfm (YM2612)    superzazu — z80 (CPU de sonido)") \
  X(T_CR_LIBS2, "Clownacy — clowncommon    Eduardo Bart — minicoro (ideia da fibra do jogo)", "Clownacy — clowncommon    Eduardo Bart — minicoro (the game fibre's design)", "Clownacy — clowncommon    Eduardo Bart — minicoro (diseño de la fibra del juego)") \
  X(T_CR_LIBS3, "Fonte Roboto (Google, Apache 2.0)    toolchain e SDK xsdk para Xbox 360", "Roboto font (Google, Apache 2.0)    xsdk toolchain and SDK for Xbox 360", "Fuente Roboto (Google, Apache 2.0)    toolchain y SDK xsdk para Xbox 360") \
  X(T_CR_GAME, "O jogo", "The game", "El juego") \
  X(T_CR_GAME1, "The Adventures of Batman & Robin (Mega Drive, 1995)", "The Adventures of Batman & Robin (Mega Drive, 1995)", "The Adventures of Batman & Robin (Mega Drive, 1995)") \
  X(T_CR_GAME2, "Clockwork Tortoise — desenvolvimento    Sega — publicação    Warner Bros. / DC Comics — licença e personagens", "Clockwork Tortoise — development    Sega — publishing    Warner Bros. / DC Comics — licence and characters", "Clockwork Tortoise — desarrollo    Sega — publicación    Warner Bros. / DC Comics — licencia y personajes") \
  X(T_CR_TRANS, "Textos do jogo", "Game text", "Textos del juego") \
  X(T_CR_TRANS1, "Português do Brasil: Matherzin / Lil Matt    Espanhol (opcional): Traducciones Wave", "Brazilian Portuguese: Matherzin / Lil Matt    Spanish (optional): Traducciones Wave", "Portugués de Brasil: Matherzin / Lil Matt    Español (opcional): Traducciones Wave") \
  X(T_CR_TEST, "Verificação da recompilação", "Recompilation verification", "Verificación de la recompilación") \
  X(T_CR_TEST1, "EZGames69 — TAS usada para conferir o jogo quadro a quadro (TASVideos 6248M)", "EZGames69 — TAS used to check the game frame by frame (TASVideos 6248M)", "EZGames69 — TAS usada para comprobar el juego cuadro a cuadro (TASVideos 6248M)") \
  X(T_CR_NOTE, "Este projeto não contém dados do jogo: ele lê a ROM que você fornece (SHA-1 conferido). Sem afiliação com Sega, Warner Bros. ou DC.", "This project contains no game data: it reads the ROM you supply (SHA-1 checked). Not affiliated with Sega, Warner Bros. or DC.", "Este proyecto no contiene datos del juego: lee la ROM que tú aportas (SHA-1 comprobado). Sin afiliación con Sega, Warner Bros. ni DC.") \
  X(T_CR_THANKS, "Obrigado por jogar!", "Thanks for playing!", "¡Gracias por jugar!")

enum {
#define X(id, pt, en, es) id,
    TEXTS
#undef X
    T_COUNT
};
static const char *const k_text[LANG_COUNT][T_COUNT] = {
#define X(id, pt, en, es) pt,
    { TEXTS },
#undef X
#define X(id, pt, en, es) en,
    { TEXTS },
#undef X
#define X(id, pt, en, es) es,
    { TEXTS },
#undef X
};
static inline const char *TR(int id) { return k_text[g_cfg.lang][id]; }

/* nomes dos trechos de fase (mesma ordem de k_stages em b360_cfg.cpp) */
static const char *const k_stage_names[LANG_COUNT][23] = {
    { "Início (padrão)", "1 · Rua", "1 · Gem Expo", "1 · Armazém", "1 · Desfile", "2 · Abertura (Batmóvel)", "2 · Elevador",
      "2 · Voo", "2 · Nuvens", "2 · Dirigível", "2 · Nave do raio", "3 · Abertura (Batmóvel)", "3 · Estúdio", "3 · Cabeça do gato",
      "3 · Cogumelos", "3 · Sala manchada", "3 · Salão das cartas", "3 · Chapeleiro", "4 · Abertura (Batmóvel)", "4 · Corredor",
      "4 · Laboratório", "4 · Tubo", "4 · Congelador" },
    { "Beginning (default)", "1 · Street", "1 · Gem Expo", "1 · Warehouse", "1 · Parade", "2 · Opening (Batmobile)", "2 · Lift",
      "2 · Flight", "2 · Clouds", "2 · Airship", "2 · Beam ship", "3 · Opening (Batmobile)", "3 · Backlot", "3 · Cat head",
      "3 · Mushrooms", "3 · Spotted room", "3 · Card hall", "3 · Mad Hatter", "4 · Opening (Batmobile)", "4 · Hall",
      "4 · Lab", "4 · Tube", "4 · Freezer" },
    { "Inicio (por defecto)", "1 · Calle", "1 · Gem Expo", "1 · Almacén", "1 · Desfile", "2 · Apertura (Batmóvil)", "2 · Ascensor",
      "2 · Vuelo", "2 · Nubes", "2 · Dirigible", "2 · Nave del rayo", "3 · Apertura (Batmóvil)", "3 · Estudio", "3 · Cabeza de gato",
      "3 · Setas", "3 · Sala moteada", "3 · Salón de cartas", "3 · Sombrerero", "4 · Apertura (Batmóvil)", "4 · Pasillo",
      "4 · Laboratorio", "4 · Tubo", "4 · Congelador" },
};
static const char *stage_name(int i) { return k_stage_names[g_cfg.lang][i]; }

/* ======================================================================== cores */
static const uint32_t C_YELLOW = 0xFFF2C230u;
static const uint32_t C_YELLOW_DK = 0xFFB88A12u;
static const uint32_t C_TEXT = 0xFFF2F3F8u;
static const uint32_t C_DIM = 0xFF8D94AFu;
static const uint32_t C_PANEL = 0xF2101424u;
static const uint32_t C_PANEL2 = 0xF2171C33u;
static const uint32_t C_LINE = 0x40FFFFFFu;

static uint32_t mul_alpha(uint32_t c, float k)
{
    float a = (float)(c >> 24) * k;
    if (a > 255.0f) a = 255.0f;
    if (a < 0.0f) a = 0.0f;
    return ((uint32_t)a << 24) | (c & 0x00FFFFFFu);
}

/* ======================================================================== linhas do menu */
enum RowType { R_CHOICE, R_SLIDER, R_TOGGLE, R_ACTION, R_INFO, R_SPACER };
enum Fmt { F_INT, F_PCT, F_LINES, F_PSG, F_LEVEL };
enum Act { A_NONE, A_RESUME, A_RESTART, A_DEFAULTS, A_QUIT };
enum { RF_RESTART = 1 };

typedef struct Row {
    RowType type;
    uint16_t label, desc;
    int *val;
    int lo, hi, step;
    Fmt fmt;
    const uint16_t *choices;       /* ids de texto */
    int nchoices;
    const int *map;                /* valor <- indice (opcional) */
    const char *(*dyn)(int idx);   /* nome dinamico da escolha */
    int dyn_count;
    uint8_t flags;
    Act act;
    int def_val;                   /* usado por X (padrao do item) */
    int dep_crt;                   /* so tem efeito com CRT ligado */
} Row;

static const char *lang_name(int i)
{
    static const char *n[LANG_COUNT] = { "Português (BR)", "English", "Español" };
    return n[i];
}
static const uint16_t ch_aspect[] = { T_AS_AUTO, T_AS_43, T_AS_169, T_AS_SQUARE };
static const uint16_t ch_ws[] = { T_WS_OFF, T_WS_169, T_WS_GP };
static const uint16_t ch_filter[] = { T_F_SHARP, T_F_BILINEAR, T_F_NEAREST };
static const uint16_t ch_crt[] = { T_C_OFF, T_C_SCAN, T_C_SLOT, T_C_APERT, T_C_LCD };
static const uint16_t ch_wloss[] = { T_WL_HALF, T_WL_ONE, T_WL_NONE };
static const uint16_t ch_gamelang[] = { T_GL_PT, T_GL_ORIG, T_GL_ES };
static const int map_gamelang[] = { GLANG_PT, GLANG_ORIG, GLANG_ES };
static const uint16_t ch_turbo[] = { T_OFF, T_MAP_A, T_MAP_B, T_MAP_C };
static const uint16_t ch_style[] = { T_ST_SHARP, T_ST_TUBE, T_ST_ARCADE, T_ST_LCD, T_ST_SOFT, T_ST_CUSTOM };
/* estilos prontos: filtro, efeito, scanlines, mascara, curvatura, brilho */
enum { STYLE_CUSTOM = 5 };
static const int k_style[STYLE_CUSTOM][6] = {
    { FILTER_SHARP, CRT_OFF, 50, 30, 25, 100 },
    { FILTER_SHARP, CRT_SLOT, 45, 30, 25, 110 },
    { FILTER_SHARP, CRT_APERTURE, 60, 35, 0, 115 },
    { FILTER_SHARP, CRT_LCD, 50, 40, 0, 105 },
    { FILTER_BILINEAR, CRT_OFF, 50, 30, 25, 100 },
};
static int s_style;
static void style_detect(void)
{
    for (int i = 0; i < STYLE_CUSTOM; i++) {
        const int *k = k_style[i];
        if (g_cfg.filter == k[0] && g_cfg.crt == k[1] && g_cfg.brightness == k[5] &&
            (k[1] == CRT_OFF || (g_cfg.scan_strength == k[2] && g_cfg.bloom == k[3] && g_cfg.curvature == k[4]))) { s_style = i; return; }
    }
    s_style = STYLE_CUSTOM;
}
static void style_apply(int i)
{
    const int *k = k_style[i];
    g_cfg.filter = k[0]; g_cfg.crt = k[1]; g_cfg.scan_strength = k[2]; g_cfg.bloom = k[3]; g_cfg.curvature = k[4]; g_cfg.brightness = k[5];
    s_style = i;
}
/* os textos do jogo que combinam com o idioma do menu */
static int glang_for(int lang) { return lang == LANG_PT ? GLANG_PT : lang == LANG_ES && core_ips_found() ? GLANG_ES : GLANG_ORIG; }
static const uint16_t ch_btn[] = { T_B_A, T_B_B, T_B_X, T_B_Y, T_B_LB, T_B_RB, T_B_LT, T_B_RT, T_B_START, T_B_NONE };
static const int map_btn[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 10 };
static const int map_lives[] = { 0, -1, 1, 3, 5, 9, 20, 50, 99 };
static char s_lives_buf[12][16];
static const char *lives_name(int i)
{
    if (i == 0) return TR(T_LIVES_ORIG);
    if (i == 1) return TR(T_LIVES_INF);
    snprintf(s_lives_buf[i], sizeof s_lives_buf[i], "%d", map_lives[i]);
    return s_lives_buf[i];
}
static const uint16_t ch_flash[] = { T_OFF, T_FL_SOFT, T_FL_STRONG };
static const uint16_t ch_cred0[] = { T_CRED_ORIG, T_CRED_INF };
static const int map_damage[] = { 100, 75, 50, 25, 0, 150, 200 };
static const char *damage_name(int i)
{
    static char b[7][8];
    if (map_damage[i] == 100) return TR(T_DMG_ORIG);
    if (!map_damage[i]) return TR(T_DMG_NONE);
    snprintf(b[i], sizeof b[i], "%d%%", map_damage[i]);
    return b[i];
}
static const int map_credits[] = { 0, -1, 1, 2, 3, 4, 5, 7, 8, 9 };
static const char *credits_name(int i)
{
    static char b[10][8];
    if (i < 2) return TR(ch_cred0[i]);
    snprintf(b[i], sizeof b[i], "%d", map_credits[i]);
    return b[i];
}
static char s_wlevel_buf[8][8];
static const char *wlevel_name(int i)
{
    if (i == 0) return TR(T_C_OFF);
    snprintf(s_wlevel_buf[i], sizeof s_wlevel_buf[i], "%d", i);
    return s_wlevel_buf[i];
}

#define ROW_CHOICE(lbl, dsc, v, arr, defv, fl) { R_CHOICE, lbl, dsc, v, 0, 0, 1, F_INT, arr, (int)(sizeof(arr) / sizeof((arr)[0])), nullptr, nullptr, 0, fl, A_NONE, defv, 0 }
#define ROW_SLIDER(lbl, dsc, v, lo, hi, st, fmt, defv, crt) { R_SLIDER, lbl, dsc, v, lo, hi, st, fmt, nullptr, 0, nullptr, nullptr, 0, 0, A_NONE, defv, crt }
#define ROW_TOGGLE(lbl, dsc, v, defv, fl) { R_TOGGLE, lbl, dsc, v, 0, 1, 1, F_INT, nullptr, 0, nullptr, nullptr, 0, fl, A_NONE, defv, 0 }
#define ROW_ACTION(lbl, dsc, a) { R_ACTION, lbl, dsc, nullptr, 0, 0, 0, F_INT, nullptr, 0, nullptr, nullptr, 0, 0, a, 0, 0 }

static const Row k_rows_general[] = {
    { R_CHOICE, T_MENU_LANG, T_MENU_LANG_D, &g_cfg.lang, 0, 0, 1, F_INT, nullptr, LANG_COUNT, nullptr, lang_name, LANG_COUNT, 0, A_NONE, LANG_PT, 0 },
    { R_CHOICE, T_GAME_LANG, T_GAME_LANG_D, &g_cfg.game_lang, 0, 0, 1, F_INT, ch_gamelang, 3, map_gamelang, nullptr, 0, 0, A_NONE, GLANG_ORIG, 0 },
    ROW_ACTION(T_RESUME, T_RESUME_D, A_RESUME),
    ROW_ACTION(T_RESTART, T_RESTART_D, A_RESTART),
    ROW_ACTION(T_DEFAULTS, T_DEFAULTS_D, A_DEFAULTS),
    { R_INFO, T_STATUS, T_STATUS_D, nullptr, 0, 0, 0, F_INT, nullptr, 0, nullptr, nullptr, 0, 0, A_NONE, 0, 0 },
    ROW_ACTION(T_QUIT, T_QUIT_D, A_QUIT),
};
static const Row k_rows_video[] = {
    ROW_CHOICE(T_STYLE, T_STYLE_D, &s_style, ch_style, 0, 0),
    ROW_CHOICE(T_ASPECT, T_ASPECT_D, &g_cfg.aspect, ch_aspect, ASPECT_AUTO, 0),
    ROW_CHOICE(T_WS, T_WS_D, &g_cfg.widescreen, ch_ws, 2, 0),
    ROW_CHOICE(T_FLASH, T_FLASH_D, &g_cfg.flashes, ch_flash, 0, 0),
    ROW_CHOICE(T_FILTER, T_FILTER_D, &g_cfg.filter, ch_filter, FILTER_SHARP, 0),
    ROW_TOGGLE(T_INTSCALE, T_INTSCALE_D, &g_cfg.int_scale, 0, 0),
    ROW_CHOICE(T_CRT, T_CRT_D, &g_cfg.crt, ch_crt, CRT_OFF, 0),
    ROW_SLIDER(T_SCAN, T_SCAN_D, &g_cfg.scan_strength, 0, 100, 5, F_PCT, 50, 1),
    ROW_SLIDER(T_MASK, T_MASK_D, &g_cfg.bloom, 0, 100, 5, F_PCT, 30, 1),
    ROW_SLIDER(T_CURV, T_CURV_D, &g_cfg.curvature, 0, 100, 5, F_PCT, 25, 1),
    ROW_SLIDER(T_OVERSCAN, T_OVERSCAN_D, &g_cfg.overscan, 0, 16, 1, F_LINES, 0, 0),
    ROW_SLIDER(T_SAT, T_SAT_D, &g_cfg.saturation, 50, 150, 5, F_PCT, 100, 0),
    ROW_SLIDER(T_BRIGHT, T_BRIGHT_D, &g_cfg.brightness, 50, 150, 5, F_PCT, 100, 0),
    ROW_SLIDER(T_CONTRAST, T_CONTRAST_D, &g_cfg.contrast, 50, 150, 5, F_PCT, 100, 0),
    ROW_TOGGLE(T_BORDERS, T_BORDERS_D, &g_cfg.borders, 1, 0),
    ROW_TOGGLE(T_MENUART, T_MENUART_D, &g_cfg.menu_art, 1, 0),
    ROW_TOGGLE(T_FPS, T_FPS_D, &g_cfg.show_fps, 0, 0),
};
static const Row k_rows_audio[] = {
    ROW_SLIDER(T_VOLUME, T_VOLUME_D, &g_cfg.volume, 0, 100, 5, F_PCT, 100, 0),
    ROW_SLIDER(T_VMUSIC, T_VSPLIT_D, &g_cfg.vol_music, 0, 100, 5, F_PCT, 100, 0),
    ROW_SLIDER(T_VSFX, T_VSPLIT_D, &g_cfg.vol_sfx, 0, 100, 5, F_PCT, 100, 0),
    ROW_TOGGLE(T_MVOICES, T_MVOICES_D, &g_cfg.music_voices, 1, 0),
    ROW_TOGGLE(T_LADDER, T_LADDER_D, &g_cfg.fm_ladder, 1, 0),
    ROW_TOGGLE(T_FMFILTER, T_FMFILTER_D, &g_cfg.fm_filter, 0, 0),
};
static const Row k_rows_game[] = {
    ROW_TOGGLE(T_AUTOSAVE, T_AUTOSAVE_D, &g_cfg.autosave, 1, 0),
    ROW_TOGGLE(T_REWIND, T_REWIND_D, &g_cfg.rewind, 1, 0),
    ROW_TOGGLE(T_SPRITES, T_SPRITES_D, &g_cfg.unlimited_sprites, 1, 0),
    { R_CHOICE, T_DAMAGE, T_DAMAGE_D, &g_cfg.damage, 0, 0, 1, F_INT, nullptr, 7, map_damage, damage_name, 7, 0, A_NONE, 100, 0 },
    { R_CHOICE, T_CREDITS_N, T_CREDITS_ND, &g_cfg.credits, 0, 0, 1, F_INT, nullptr, 10, map_credits, credits_name, 10, 0, A_NONE, 0, 0 },
    { R_CHOICE, T_WLEVEL, T_WLEVEL_D, &g_cfg.weapon_level, 0, 0, 1, F_INT, nullptr, 7, nullptr, wlevel_name, 7, 0, A_NONE, 0, 0 },
    { R_CHOICE, T_LIVES, T_LIVES_D, &g_cfg.lives, 0, 0, 1, F_INT, nullptr, 9, map_lives, lives_name, 9, 0, A_NONE, 0, 0 },
    ROW_CHOICE(T_WLOSS, T_WLOSS_D, &g_cfg.weapon_loss, ch_wloss, 0, 0),
    { R_CHOICE, T_START, T_START_D, &g_cfg.start_stage, 0, 0, 1, F_INT, nullptr, 23, nullptr, stage_name, 23, 0, A_NONE, 0, 0 },
    ROW_TOGGLE(T_SIXBTN, T_SIXBTN_D, &g_cfg.six_button, 0, RF_RESTART),
};
static const Row k_rows_controls[] = {
    { R_CHOICE, T_MAP_A, T_MAP_D, &g_cfg.map[0], 0, 0, 1, F_INT, ch_btn, 10, map_btn, nullptr, 0, 0, A_NONE, 2, 0 },
    { R_CHOICE, T_MAP_B, T_MAP_D, &g_cfg.map[1], 0, 0, 1, F_INT, ch_btn, 10, map_btn, nullptr, 0, 0, A_NONE, 0, 0 },
    { R_CHOICE, T_MAP_C, T_MAP_D, &g_cfg.map[2], 0, 0, 1, F_INT, ch_btn, 10, map_btn, nullptr, 0, 0, A_NONE, 1, 0 },
    { R_CHOICE, T_MAP_START, T_MAP_D, &g_cfg.map[3], 0, 0, 1, F_INT, ch_btn, 10, map_btn, nullptr, 0, 0, A_NONE, 8, 0 },
    { R_CHOICE, T_MAP_X, T_MAP_D, &g_cfg.map[4], 0, 0, 1, F_INT, ch_btn, 10, map_btn, nullptr, 0, 0, A_NONE, 3, 0 },
    { R_CHOICE, T_MAP_Y, T_MAP_D, &g_cfg.map[5], 0, 0, 1, F_INT, ch_btn, 10, map_btn, nullptr, 0, 0, A_NONE, 4, 0 },
    { R_CHOICE, T_MAP_Z, T_MAP_D, &g_cfg.map[6], 0, 0, 1, F_INT, ch_btn, 10, map_btn, nullptr, 0, 0, A_NONE, 5, 0 },
    { R_CHOICE, T_MAP_MODE, T_MAP_D, &g_cfg.map[7], 0, 0, 1, F_INT, ch_btn, 10, map_btn, nullptr, 0, 0, A_NONE, 6, 0 },
    ROW_SLIDER(T_DEADZONE, T_DEADZONE_D, &g_cfg.deadzone, 0, 50, 5, F_PCT, 25, 0),
    ROW_TOGGLE(T_RUMBLE, T_RUMBLE_D, &g_cfg.rumble, 1, 0),
    ROW_CHOICE(T_TURBO, T_TURBO_D, &g_cfg.turbo, ch_turbo, 0, 0),
    ROW_TOGGLE(T_SWAP, T_SWAP_D, &g_cfg.swap_pads, 0, 0),
};

enum { TAB_GENERAL, TAB_SAVE, TAB_VIDEO, TAB_AUDIO, TAB_GAME, TAB_CONTROLS, TAB_CREDITS, TAB_COUNT };
struct Tab { int name; const Row *rows; int n; };
static const Tab k_tabs[TAB_COUNT] = {
    { T_TAB_GENERAL, k_rows_general, (int)(sizeof k_rows_general / sizeof k_rows_general[0]) },
    { T_TAB_SAVE, nullptr, SAVE_SLOTS },
    { T_TAB_VIDEO, k_rows_video, (int)(sizeof k_rows_video / sizeof k_rows_video[0]) },
    { T_TAB_AUDIO, k_rows_audio, (int)(sizeof k_rows_audio / sizeof k_rows_audio[0]) },
    { T_TAB_GAME, k_rows_game, (int)(sizeof k_rows_game / sizeof k_rows_game[0]) },
    { T_TAB_CONTROLS, k_rows_controls, (int)(sizeof k_rows_controls / sizeof k_rows_controls[0]) },
    { T_TAB_CREDITS, nullptr, 0 },
};

/* ======================================================================== estado */
static int s_open;
static int s_quit_req, s_restart_req;
static int s_tab, s_sel[TAB_COUNT], s_scroll[TAB_COUNT];
static float s_anim;            /* 0..1 abertura */
static int s_peek;
static uint16_t s_prev_btn;
static int s_hold, s_hold_btn;  /* repeticao */
enum { CF_NONE, CF_RESTART, CF_DEFAULTS, CF_QUIT, CF_LOAD, CF_OVER, CF_NEED };
static int s_confirm;           /* CF_* */
enum { SCR_NONE, SCR_LANG, SCR_CONTINUE };
static int s_screen, s_screen_sel;   /* as telas de antes do jogo */
static float s_screen_a;
static int s_confirm_sel;
static char s_toast[96];
static int s_toast_t;
static float s_credit_y;
static int s_credit_idle;
static int s_dirty;
static uint32_t s_frame;

extern "C" int menu_is_open(void) { return s_open || s_screen; }
extern "C" int menu_quit_requested(void) { return s_quit_req; }
extern "C" int menu_restart_requested(void) { return s_restart_req; }

static void toast(const char *s)
{
    snprintf(s_toast, sizeof s_toast, "%s", s);
    s_toast_t = 150;
}

static int choice_count(const Row &r) { return r.nchoices; }
static int choice_index(const Row &r)
{
    const int v = *r.val;
    if (r.map) {
        for (int i = 0; i < r.nchoices; i++)
            if (r.map[i] == v) return i;
        return 0;
    }
    return v < 0 ? 0 : (v >= r.nchoices ? r.nchoices - 1 : v);
}
static void choice_set(const Row &r, int idx)
{
    *r.val = r.map ? r.map[idx] : idx;
}
static const char *choice_text(const Row &r, int idx)
{
    if (r.dyn) return r.dyn(idx);
    return TR(r.choices[idx]);
}

static void apply_all(void)
{
    cfg_apply();
}

static void change_row(const Row &r, int dir)
{
    if (!r.val) return;
    if (r.val == &s_style) {   /* Personalizado so aparece; nao se escolhe */
        style_apply(s_style == STYLE_CUSTOM ? (dir > 0 ? 0 : STYLE_CUSTOM - 1) : (s_style + dir + STYLE_CUSTOM) % STYLE_CUSTOM);
        s_dirty = 1;
        apply_all();
        return;
    }
    const int before = *r.val;
    switch (r.type) {
    case R_CHOICE: {
        int n = choice_count(r), i = choice_index(r);
        i = (i + dir + n) % n;
        choice_set(r, i);
        break;
    }
    case R_TOGGLE:
        *r.val = !*r.val;
        break;
    case R_SLIDER: {
        int v = *r.val + dir * r.step;
        if (v < r.lo) v = r.lo;
        if (v > r.hi) v = r.hi;
        *r.val = v;
        break;
    }
    default: break;
    }
    if (*r.val != before) {
        if (r.val == &g_cfg.game_lang && g_cfg.game_lang == GLANG_ES && !core_ips_found()) {   /* sem o arquivo: pula o espanhol */
            toast(TR(T_NO_IPS));
            choice_set(r, (choice_index(r) + dir + r.nchoices) % r.nchoices);
        }
        if (r.val == &g_cfg.lang && g_cfg.game_lang == glang_for(before)) g_cfg.game_lang = glang_for(g_cfg.lang);
        s_dirty = 1;
        style_detect();
        apply_all();
        if (r.flags & RF_RESTART) { s_confirm = CF_NEED; s_confirm_sel = 1; }
    }
}

static void reset_row(const Row &r)
{
    if (!r.val) return;
    if (*r.val == r.def_val) return;
    *r.val = r.def_val;
    if (r.val == &s_style) style_apply(0);
    s_dirty = 1;
    style_detect();
    apply_all();
    if (r.flags & RF_RESTART) { s_confirm = CF_NEED; s_confirm_sel = 1; }
}

static void menu_close(void);
static int s_quit_wait;   /* sair/reiniciar: primeiro o jogo em andamento vai para o disco */
static void leave(int restart)
{
    cfg_save();
    if (g_cfg.autosave && core_playing()) core_request_save(SAVE_AUTO);
    s_quit_wait = restart ? 1 : 2;
    if (restart) toast(TR(T_RESTARTING));
}
static void do_action(Act a)
{
    switch (a) {
    case A_RESUME: menu_close(); break;
    case A_RESTART: s_confirm = CF_RESTART; s_confirm_sel = 1; break;
    case A_DEFAULTS: s_confirm = CF_DEFAULTS; s_confirm_sel = 1; break;
    case A_QUIT: s_confirm = CF_QUIT; s_confirm_sel = 1; break;
    default: break;
    }
}

static void do_confirm(void)
{
    const int c = s_confirm;
    s_confirm = 0;
    if (c == CF_RESTART || c == CF_NEED) {
        leave(1);
    } else if (c == CF_LOAD) {
        core_request_load(s_sel[TAB_SAVE]);
    } else if (c == CF_OVER) {
        core_request_save(s_sel[TAB_SAVE]);
    } else if (c == CF_DEFAULTS) {
        const int lang = g_cfg.lang, gl = g_cfg.game_lang;
        cfg_defaults();
        g_cfg.lang = lang;
        g_cfg.game_lang = gl;
        g_cfg.lang_ok = 1;
        style_detect();
        apply_all();
        s_dirty = 1;
        toast(TR(T_DEFAULTED));
    } else if (c == CF_QUIT) {
        leave(0);
    }
}

/* ---- salvar e carregar ---- */
static void slot_load(int slot)
{
    const SaveInfo *in = save_info(slot);
    if (in->state == SAVE_OTHER_BUILD) {   /* o estado nao vale nesta versao; o trecho, sim */
        g_start_override = cfg_stage_of(in->section);
        apply_all();
        toast(TR(T_SV_OLDSET));
        return;
    }
    if (core_playing()) { s_confirm = CF_LOAD; s_confirm_sel = 0; }
    else core_request_load(slot);
}
static void slot_save(int slot)
{
    if (slot == SAVE_AUTO) return;
    if (!core_playing()) { toast(TR(T_SV_NOTNOW)); return; }
    if (save_info(slot)->state != SAVE_EMPTY) { s_confirm = CF_OVER; s_confirm_sel = 0; }
    else core_request_save(slot);
}

/* ---- telas de antes do jogo ---- */
static void screen_next(int from)
{
    s_screen_sel = 0;
    s_screen_a = 0.0f;
    if (from < SCR_CONTINUE && g_cfg.autosave && save_info(SAVE_AUTO)->state != SAVE_EMPTY &&
        (save_info(SAVE_AUTO)->state == SAVE_OK || cfg_stage_of(save_info(SAVE_AUTO)->section) > 0)) { s_screen = SCR_CONTINUE; return; }
    s_screen = SCR_NONE;
    core_set_paused(0);
}
extern "C" void menu_boot(int ask)
{
    style_detect();
    if (!ask) return;
    core_set_paused(1);
    if (!g_cfg.lang_ok) { s_screen = SCR_LANG; s_screen_sel = g_cfg.lang; s_screen_a = 0.0f; }
    else screen_next(SCR_LANG);
}
static void screen_lang(int lang)
{
    g_cfg.lang = lang;
    g_cfg.game_lang = glang_for(lang);
    apply_all();
}
static void screen_input(uint16_t edge)
{
    if (s_screen == SCR_LANG) {
        if (edge & (PAD_RIGHT | PAD_DOWN)) { s_screen_sel = (s_screen_sel + 1) % LANG_COUNT; screen_lang(s_screen_sel); }
        if (edge & (PAD_LEFT | PAD_UP)) { s_screen_sel = (s_screen_sel + LANG_COUNT - 1) % LANG_COUNT; screen_lang(s_screen_sel); }
        if (edge & (PAD_A | PAD_START)) {
            screen_lang(s_screen_sel);
            g_cfg.lang_ok = 1;
            cfg_save();
            screen_next(SCR_LANG);
        }
        return;
    }
    if (edge & (PAD_RIGHT | PAD_DOWN | PAD_LEFT | PAD_UP)) s_screen_sel ^= 1;
    if ((edge & PAD_B) || ((edge & (PAD_A | PAD_START)) && s_screen_sel == 1)) { screen_next(SCR_CONTINUE); return; }
    if (edge & (PAD_A | PAD_START)) {
        if (save_info(SAVE_AUTO)->state == SAVE_OTHER_BUILD) {
            g_start_override = cfg_stage_of(save_info(SAVE_AUTO)->section);
            apply_all();
            screen_next(SCR_CONTINUE);
        } else core_request_load(SAVE_AUTO);   /* a tela sai quando o jogo carregar */
    }
}

/* ---- abrir/fechar ---- */
static void menu_open(void)
{
    s_open = 1;
    s_anim = 0.0f;
    s_confirm = 0;
    style_detect();
    if (g_cfg.autosave && core_playing()) core_request_save(SAVE_AUTO);
    core_set_paused(1);
}
extern "C" void menu_pad_lost(void)   /* o controle de um jogador caiu: pausa e avisa */
{
    if (s_open || s_screen || core_failed()) return;
    menu_open();
    toast(TR(T_PAD_LOST));
}
static void menu_close(void)
{
    s_open = 0;
    s_confirm = 0;
    if (s_dirty) { cfg_save(); s_dirty = 0; }
    apply_all();
    core_set_paused(0);
}

/* ---- entrada ---- */
static int step_dir(uint16_t btn, uint16_t edge, int *repeat)
{
    /* devolve 1 se `btn` disparou agora (borda ou repeticao) */
    *repeat = 0;
    if (edge & btn) { s_hold = 0; s_hold_btn = btn; return 1; }
    if ((btn & s_prev_btn) && s_hold_btn == btn) {
        s_hold++;
        if (s_hold > 22 && ((s_hold - 22) % 4) == 0) { *repeat = 1; return 1; }
    }
    return 0;
}

static const Row *cur_row(void)
{
    const Tab &t = k_tabs[s_tab];
    if (!t.rows) return nullptr;
    return &t.rows[s_sel[s_tab]];
}

extern "C" void menu_update(const XPad pads[4])
{
    s_frame++;
    if (s_toast_t > 0) s_toast_t--;
    /* qualquer controle conectado comanda o menu; o primeiro com botao mexido */
    uint16_t btn = 0;
    int connected = 0;
    for (int i = 0; i < 4; i++) {
        if (!pads[i].connected) continue;
        connected = 1;
        btn |= pads[i].buttons;
        /* analogico esquerdo como direcional */
        if (pads[i].ly > 16000) btn |= PAD_UP;
        if (pads[i].ly < -16000) btn |= PAD_DOWN;
        if (pads[i].lx < -16000) btn |= PAD_LEFT;
        if (pads[i].lx > 16000) btn |= PAD_RIGHT;
    }
    (void)connected;
    const uint16_t edge = (uint16_t)(btn & ~s_prev_btn);

    switch (core_take_event()) {
    case CORE_EVT_SAVED: toast(TR(T_SV_SAVED)); break;
    case CORE_EVT_SAVE_FAIL: toast(TR(T_SV_SAVEFAIL)); break;
    case CORE_EVT_LOAD_FAIL:
        toast(TR(T_SV_LOADFAIL));
        if (s_screen) screen_next(SCR_CONTINUE);
        break;
    case CORE_EVT_LOADED:
        toast(TR(T_SV_LOADED));
        if (s_screen) screen_next(SCR_CONTINUE);
        else if (s_open) menu_close();
        break;
    default: break;
    }
    if (s_quit_wait) {
        static int t;
        if (!core_requests_pending() || ++t > 300) { if (s_quit_wait == 1) s_restart_req = 1; else s_quit_req = 1; }
        s_prev_btn = btn;
        return;
    }
    if (s_screen && core_failed()) s_screen = SCR_NONE;
    if (s_screen) {
        if (s_screen_a < 1.0f) s_screen_a += 0.08f;
        if (s_screen_a > 1.0f) s_screen_a = 1.0f;
        if (!core_requests_pending()) screen_input(edge);
    } else if (!s_open) {
        bool quick = false;
        for (int i = 0; i < 4; i++) quick |= pad_quick(&pads[i]) != 0;
        if (edge & PAD_BACK) menu_open();
        else if (quick && !core_requests_pending() && !core_failed()) {   /* sem parar o jogo e sem perguntar: o espaco e' so do atalho */
            if (edge & PAD_RB) {
                if (core_playing()) core_request_save(SAVE_QUICK);
                else toast(TR(T_SV_NOTNOW));
            } else if (edge & PAD_LB) {
                if (save_info(SAVE_QUICK)->state == SAVE_OK) core_request_load(SAVE_QUICK);
                else toast(TR(save_info(SAVE_QUICK)->state == SAVE_EMPTY ? T_SV_NOQUICK : T_SV_LOADFAIL));
            }
        }
    } else {
        if (s_anim < 1.0f) s_anim += 0.12f;
        if (s_anim > 1.0f) s_anim = 1.0f;
        s_peek = (btn & PAD_Y) != 0 && !s_confirm;
        int rep;
        if (s_confirm) {
            if (step_dir(PAD_LEFT, edge, &rep) || step_dir(PAD_RIGHT, edge, &rep)) s_confirm_sel ^= 1;
            if ((edge & (PAD_B | PAD_BACK)) || ((edge & PAD_A) && s_confirm_sel)) {
                if (s_confirm == CF_NEED) toast(TR(T_NEXT_TIME));
                s_confirm = CF_NONE;
            } else if (edge & PAD_A) do_confirm();
        } else if (!s_peek) {
            const Tab &t = k_tabs[s_tab];
            if (edge & (PAD_B | PAD_BACK | PAD_START)) {
                menu_close();
            } else {
                if (edge & PAD_RB) { s_tab = (s_tab + 1) % TAB_COUNT; s_credit_idle = 0; }
                if (edge & PAD_LB) { s_tab = (s_tab + TAB_COUNT - 1) % TAB_COUNT; s_credit_idle = 0; }
                if (s_tab == TAB_CREDITS) {
                    if (btn & PAD_DOWN) { s_credit_y += 6.0f; s_credit_idle = 0; }
                    if (btn & PAD_UP) { s_credit_y -= 6.0f; s_credit_idle = 0; }
                    if (s_credit_y < 0) s_credit_y = 0;
                } else if (s_tab == TAB_SAVE) {
                    int &sel = s_sel[TAB_SAVE];
                    if (step_dir(PAD_RIGHT, edge, &rep)) sel = (sel + 1) % SAVE_SLOTS;
                    if (step_dir(PAD_LEFT, edge, &rep)) sel = (sel + SAVE_SLOTS - 1) % SAVE_SLOTS;
                    if (!core_requests_pending()) {
                        if (edge & PAD_X) slot_save(sel);
                        else if (edge & PAD_A) { if (save_info(sel)->state != SAVE_EMPTY) slot_load(sel); else slot_save(sel); }
                    }
                } else if (t.rows) {
                    int &sel = s_sel[s_tab];
                    if (step_dir(PAD_DOWN, edge, &rep)) { sel = (sel + 1) % t.n; }
                    if (step_dir(PAD_UP, edge, &rep)) { sel = (sel + t.n - 1) % t.n; }
                    const Row &r = t.rows[sel];
                    if (step_dir(PAD_RIGHT, edge, &rep)) change_row(r, 1);
                    if (step_dir(PAD_LEFT, edge, &rep)) change_row(r, -1);
                    if (edge & PAD_A) {
                        if (r.type == R_ACTION) do_action(r.act);
                        else if (r.type == R_CHOICE || r.type == R_TOGGLE) change_row(r, 1);
                    }
                    if (edge & PAD_X) reset_row(r);
                }
            }
        }
        /* o menu come os botoes: o jogo nao os ve */
    }
    s_prev_btn = btn;
}

/* ======================================================================== desenho */
static void draw_button_hint(float &x, float y, uint32_t color, const char *letter, const char *label, float alpha)
{
    ui_shape(UI_SH_CIRCLE, x, y + 2, 26, 26, mul_alpha(color, alpha));
    ui_text_center(x + 13, y + 3, UI_FONT_S, mul_alpha(0xFF10131F, alpha), letter);
    x += 33;
    x = ui_text(x, y + 3, UI_FONT_S, mul_alpha(C_TEXT, alpha), label);
    x += 22;
}

static void fmt_value(const Row &r, char *out, size_t n)
{
    const int v = *r.val;
    switch (r.fmt) {
    case F_PCT: snprintf(out, n, "%d%%", v); break;
    case F_LINES: snprintf(out, n, "%d", v); break;
    case F_PSG: snprintf(out, n, "%d%%", 800 / (v ? v : 1)); break;
    default: snprintf(out, n, "%d", v); break;
    }
}

static void draw_row(const Row &r, float x, float y, float w, float h, int selected, float a)
{
    const float ra = a;
    const bool crt_off = r.dep_crt && g_cfg.crt == CRT_OFF;
    uint32_t tcol = selected ? C_TEXT : mul_alpha(C_TEXT, 0.82f);
    if (crt_off) tcol = mul_alpha(C_DIM, 0.8f);
    if (selected) {
        ui_round(x, y, w, h, 12, mul_alpha(0x30F2C230u, ra));
        ui_rect(x, y + 6, 4, h - 12, mul_alpha(C_YELLOW, ra));
    }
    /* rotulo */
    char lbl[96];
    snprintf(lbl, sizeof lbl, "%s", TR(r.label));
    float lx = x + 22;
    lx = ui_text(lx, y + (h - ui_line_height(UI_FONT_M)) * 0.5f, UI_FONT_M, mul_alpha(tcol, ra), lbl);
    if (r.flags & RF_RESTART) ui_text(lx + 8, y + 12, UI_FONT_S, mul_alpha(C_YELLOW_DK, ra), TR(T_NEEDS_RESTART_TAG));
    const float ry = x + w - 22;
    const float ty = y + (h - ui_line_height(UI_FONT_M)) * 0.5f;
    switch (r.type) {
    case R_CHOICE: {
        const char *s = choice_text(r, choice_index(r));
        const uint32_t vc = selected ? C_YELLOW : mul_alpha(C_TEXT, 0.9f);
        float tw = ui_text_width(UI_FONT_M, s);
        if (selected) {
            ui_shape(UI_SH_TRI_R, ry - 14, y + h * 0.5f - 9, 16, 18, mul_alpha(C_YELLOW, ra));
            ui_text_right(ry - 24, ty, UI_FONT_M, mul_alpha(vc, ra), s);
            ui_shape(UI_SH_TRI_L, ry - 24 - tw - 28, y + h * 0.5f - 9, 16, 18, mul_alpha(C_YELLOW, ra));
        } else {
            ui_text_right(ry, ty, UI_FONT_M, mul_alpha(vc, ra), s);
        }
        break;
    }
    case R_TOGGLE: {
        const bool on = *r.val != 0;
        const float pw = 62, ph = 30, px = ry - pw, py = y + (h - ph) * 0.5f;
        ui_round(px, py, pw, ph, 15, mul_alpha(on ? C_YELLOW : 0xFF3A4060u, ra));
        const float kx = on ? px + pw - ph + 3 : px + 3;
        ui_shape(UI_SH_CIRCLE, kx, py + 3, ph - 6, ph - 6, mul_alpha(on ? 0xFF1A1500u : 0xFFD7DAEBu, ra));
        ui_text_right(px - 14, ty, UI_FONT_M, mul_alpha(on ? C_YELLOW : C_DIM, ra), on ? TR(T_ON) : TR(T_OFF));
        break;
    }
    case R_SLIDER: {
        char v[24];
        fmt_value(r, v, sizeof v);
        const float bw = 260, bh = 10, bx = ry - 86 - bw, by = y + (h - bh) * 0.5f;
        ui_round(bx, by, bw, bh, 5, mul_alpha(0xFF2B3050u, ra));
        float frac = (float)(*r.val - r.lo) / (float)(r.hi - r.lo);
        if (r.fmt == F_PSG) frac = (float)(*r.val - r.lo) / (float)(r.hi - r.lo);
        if (frac < 0) frac = 0;
        if (frac > 1) frac = 1;
        const float fw = bw * frac;
        if (fw > 3) ui_round(bx, by, fw, bh, 5, mul_alpha(crt_off ? C_DIM : C_YELLOW, ra));
        ui_shape(UI_SH_CIRCLE, bx + fw - 10, by + bh * 0.5f - 10, 20, 20, mul_alpha(selected ? 0xFFFFFFFFu : 0xFFC8CCE0u, ra));
        ui_text_right(ry, ty, UI_FONT_M, mul_alpha(selected ? C_YELLOW : C_TEXT, ra), v);
        break;
    }
    case R_ACTION:
        if (selected) ui_shape(UI_SH_TRI_R, ry - 16, y + h * 0.5f - 9, 16, 18, mul_alpha(C_YELLOW, ra));
        break;
    case R_INFO: {
        char s[96];
        snprintf(s, sizeof s, "%.1f fps · %s", (double)core_fps(), core_failed() ? "!" : "OK");
        ui_text_right(ry, ty, UI_FONT_M, mul_alpha(C_DIM, ra), s);
        break;
    }
    default: break;
    }
}

struct CreditLine { int kind; int id; };   /* kind: 0 cabecalho, 1 nome, 2 texto pequeno, 3 espaco */
static const CreditLine k_credits[] = {
    { 0, T_CR_PORT }, { 1, T_CR_PORT1 }, { 2, T_CR_PORT2 }, { 3, 0 },
    { 0, T_CR_ART }, { 1, T_CR_PORT1 }, { 2, T_CR_ART2 }, { 3, 0 },
    { 0, T_CR_PCPORT }, { 1, T_CR_PCPORT1 }, { 2, T_CR_PCPORT2 }, { 3, 0 },
    { 0, T_CR_ENGINE }, { 1, T_CR_ENGINE1 }, { 2, T_CR_ENGINE2 }, { 3, 0 },
    { 0, T_CR_LIBS }, { 2, T_CR_LIBS1 }, { 2, T_CR_LIBS2 }, { 2, T_CR_LIBS3 }, { 3, 0 },
    { 0, T_CR_GAME }, { 1, T_CR_GAME1 }, { 2, T_CR_GAME2 }, { 3, 0 },
    { 0, T_CR_TRANS }, { 1, T_CR_TRANS1 }, { 3, 0 },
    { 0, T_CR_TEST }, { 2, T_CR_TEST1 }, { 3, 0 },
    { 2, T_CR_NOTE }, { 3, 0 }, { 0, T_CR_THANKS },
};

static void draw_credits(float x, float y, float w, float h, float a)
{
    const int n = (int)(sizeof k_credits / sizeof k_credits[0]);
    /* altura total */
    float total = 0;
    for (int i = 0; i < n; i++) {
        const CreditLine &c = k_credits[i];
        total += c.kind == 0 ? 40 : c.kind == 1 ? 38 : c.kind == 3 ? 20 : 0;
        if (c.kind == 2) total += ui_text_wrap_height(w - 120, UI_FONT_S, TR(c.id)) + 6;
    }
    if (s_credit_idle < 90) s_credit_idle++;
    else s_credit_y += 0.6f;
    const float maxs = total - h + 30;
    if (maxs < 0) s_credit_y = 0;
    else if (s_credit_y > maxs) { s_credit_y = maxs; }
    float cy = y + 12 - s_credit_y;
    for (int i = 0; i < n; i++) {
        const CreditLine &c = k_credits[i];
        const char *s = TR(c.id);
        float hh = 0;
        if (c.kind == 0) hh = 40;
        else if (c.kind == 1) hh = 38;
        else if (c.kind == 3) hh = 20;
        else hh = ui_text_wrap_height(w - 120, UI_FONT_S, s) + 6;
        const float vis = (cy + hh < y || cy > y + h) ? 0.0f : 1.0f;
        if (vis > 0) {
            /* esmaece nas bordas */
            float edge = 1.0f;
            if (cy < y + 20) edge = (cy - y + 20) / 40.0f;
            if (cy + hh > y + h - 20) edge = (y + h - (cy + hh) + 20) / 40.0f;
            if (edge < 0) edge = 0;
            if (edge > 1) edge = 1;
            const float ea = a * edge;
            if (c.kind == 0) {
                ui_text_center(x + w * 0.5f, cy + 4, UI_FONT_L, mul_alpha(C_YELLOW, ea), s);
            } else if (c.kind == 1) {
                ui_text_center(x + w * 0.5f, cy + 4, UI_FONT_M, mul_alpha(C_TEXT, ea), s);
            } else if (c.kind == 2) {
                /* texto centrado por linha */
                ui_text_wrap_center(x + w * 0.5f, cy, w - 120, UI_FONT_S, mul_alpha(C_DIM, ea), s);
            }
        }
        cy += hh;
    }
}

/* ---- espacos salvos ---- */
static void thumbs_sync(void)
{
    static uint32_t gen;
    if (gen == save_gen()) return;
    gen = save_gen();
    for (int i = 0; i < SAVE_SLOTS; i++)
        if (save_info(i)->state != SAVE_EMPTY) ui_image_set(i, save_thumb(i));
}
static void save_when(int slot, char *out, size_t n)
{
    const time_t t = (time_t)save_info(slot)->when;
    struct tm tmv;
    memset(&tmv, 0, sizeof tmv);
    localtime_r(&t, &tmv);
    strftime(out, n, g_cfg.lang == LANG_EN ? "%m/%d/%Y  %H:%M" : "%d/%m/%Y  %H:%M", &tmv);
}
static const char *save_place(int slot)
{
    const int st = cfg_stage_of(save_info(slot)->section);
    return st ? stage_name(st) : TR(T_SV_TITLE);
}
static void draw_saves(float x, float y, float w, float h, float a)
{
    thumbs_sync();
    ui_text_wrap(x + 12, y + 2, w - 24, UI_FONT_S, mul_alpha(C_TEXT, a * 0.85f), TR(T_SV_HEAD));
    const float gap = 14, cw = (w - gap * (SAVE_SLOTS - 1)) / SAVE_SLOTS, cy = y + 74, th = (cw - 16) * 9.0f / 16.0f, ch = th + 146;
    (void)h;
    for (int i = 0; i < SAVE_SLOTS; i++) {
        const float cx = x + i * (cw + gap);
        const bool sel = i == s_sel[TAB_SAVE], full = save_info(i)->state != SAVE_EMPTY;
        if (sel) ui_round(cx - 3, cy - 3, cw + 6, ch + 6, 17, mul_alpha(C_YELLOW, a));
        ui_round(cx, cy, cw, ch, 14, mul_alpha(sel ? 0xFF1F2647u : 0xFF171C33u, a));
        if (full) ui_image(i, cx + 8, cy + 8, cw - 16, th, mul_alpha(0xFFFFFFFFu, a));
        else {
            ui_rect(cx + 8, cy + 8, cw - 16, th, mul_alpha(0xFF0C1020u, a));
            ui_text_center(cx + cw * 0.5f, cy + 8 + th * 0.5f - 14, UI_FONT_M, mul_alpha(C_DIM, a), TR(T_SV_EMPTY));
        }
        char t[64];
        if (i == SAVE_AUTO) snprintf(t, sizeof t, "%s", TR(T_SV_AUTO));
        else if (i == SAVE_QUICK) snprintf(t, sizeof t, "%s", TR(T_SV_QUICK));
        else snprintf(t, sizeof t, "%s %d", TR(T_SV_SLOT), i);
        ui_text(cx + 12, cy + th + 16, UI_FONT_M, mul_alpha(sel ? C_YELLOW : C_TEXT, a), t);
        if (!full) continue;
        ui_text_wrap(cx + 12, cy + th + 50, cw - 20, UI_FONT_S, mul_alpha(C_TEXT, a), save_place(i));
        if (save_info(i)->state == SAVE_OTHER_BUILD) snprintf(t, sizeof t, "%s", TR(T_SV_OLD));
        else {   /* o cartao e' estreito: sem o ano */
            save_when(i, t, sizeof t);
            const size_t n = strlen(t);
            if (n > 12 && t[2] == '/') memmove(t + 5, t + n - 7, 8);
        }
        ui_text(cx + 12, cy + th + 106, UI_FONT_S, mul_alpha(C_DIM, a), t);
    }
}

/* ---- idioma (primeira vez) e continuar ---- */
static void draw_brand(float W, float a)
{
    const int lang = s_screen == SCR_LANG ? s_screen_sel : g_cfg.lang;
    ui_art(ART_LOGO + lang, W * 0.5f - k_art[ART_LOGO].w * 0.5f, 10, mul_alpha(0xFFFFFFFFu, a));
}
/* a arte que combina com o trecho do jogo */
static int bg_of(unsigned section)
{
    const int st = cfg_stage_of(section);
    return st <= 0 ? BG_GOTHAM : st <= 4 ? BG_PARQUE : st <= 10 ? BG_VILOES : st <= 17 ? BG_GOTHAM : BG_GELO;
}
/* o que sobra em volta da imagem do jogo */
static void draw_borders(float W, float H)
{
    const int bg = bg_of(core_section());
    const float x = (W - g_rect_w) * 0.5f, y = (H - g_rect_h) * 0.5f;
    const uint32_t c = 0xFFB0B0B0u, dark = 0x90000000u;
    if (y >= 1) { ui_bg(bg, W, H, 0, 0, W, y, c, c); ui_bg(bg, W, H, 0, H - y, W, y, c, c); }
    if (x < 1) return;
    ui_bg(bg, W, H, 0, y, x, H - 2 * y, c, c);
    ui_bg(bg, W, H, W - x, y, x, H - 2 * y, c, c);
    const float s = x < 24 ? x : 24;       /* sombra junto da imagem */
    ui_rect_h(x - s, y, s, H - 2 * y, 0, dark);
    ui_rect_h(W - x, y, s, H - 2 * y, dark, 0);
}
static void draw_screen(float W, float H)
{
    const float a = s_screen_a;
    ui_rect_v(0, 0, W, H, 0xFF10152Bu, 0xFF05060Cu);
    if (g_cfg.menu_art) {
        ui_bg(s_screen == SCR_CONTINUE ? bg_of(save_info(SAVE_AUTO)->section) : BG_GOTHAM, W, H, 0, 0, W, H, mul_alpha(0xFFFFFFFFu, a), mul_alpha(0xFFFFFFFFu, a));
        ui_rect_v(0, 0, W, H, 0x70080A16u, 0xD8080A16u);
    }
    draw_brand(W, a);
    if (s_screen == SCR_LANG) {
        static const char *const ask[LANG_COUNT] = { "Escolha o idioma", "Choose your language", "Elige tu idioma" };
        ui_text_center(W * 0.5f, 236, UI_FONT_L, mul_alpha(C_YELLOW, a), ask[s_screen_sel]);
        const float cw = 330, ch = 150, gap = 26, x0 = (W - 3 * cw - 2 * gap) * 0.5f, y = 312;
        for (int i = 0; i < LANG_COUNT; i++) {
            const float x = x0 + i * (cw + gap);
            const bool sel = i == s_screen_sel;
            if (sel) { ui_shadow(x, y + 6, cw, ch, 26, mul_alpha(0x80000000u, a)); ui_round(x - 4, y - 4, cw + 8, ch + 8, 22, mul_alpha(C_YELLOW, a)); }
            ui_round(x, y, cw, ch, 18, mul_alpha(sel ? 0xFF1F2647u : 0xFF171C33u, a));
            ui_text_center(x + cw * 0.5f, y + 24, UI_FONT_L, mul_alpha(sel ? C_TEXT : C_DIM, a), lang_name(i));
            ui_text_wrap_center(x + cw * 0.5f, y + 78, cw - 48, UI_FONT_S, mul_alpha(sel ? C_TEXT : C_DIM, a * 0.85f), k_text[i][T_LANG_SUB]);
        }
        static const char *const later[LANG_COUNT] = { "Dá para trocar depois: Back abre o menu, e o idioma é a primeira opção.",
            "You can change it later: Back opens the menu, and language is the first option.",
            "Puedes cambiarlo después: Back abre el menú y el idioma es la primera opción." };
        ui_text_center(W * 0.5f, 510, UI_FONT_S, mul_alpha(C_TEXT, a * 0.9f), later[s_screen_sel]);
        const char *ok = TR(T_HINT_OK);
        float hx = (W - 33 - ui_text_width(UI_FONT_S, ok)) * 0.5f;
        draw_button_hint(hx, 570, 0xFF5BC236u, "A", ok, a);
        return;
    }
    thumbs_sync();
    const bool old = save_info(SAVE_AUTO)->state == SAVE_OTHER_BUILD;
    const float tw = 448, th = 252, x = W * 0.5f - tw - 14, y = 300;
    if (g_cfg.menu_art) ui_round(x - 28, 236, 966, 344, 22, mul_alpha(0xD8101424u, a));
    ui_text_center(W * 0.5f, 246, UI_FONT_L, mul_alpha(C_YELLOW, a), TR(T_CONT_ASK));
    ui_shadow(x, y + 8, tw, th, 30, mul_alpha(0xA0000000u, a));
    ui_round(x - 5, y - 5, tw + 10, th + 10, 12, mul_alpha(0xFF2B3050u, a));
    ui_image(SAVE_AUTO, x, y, tw, th, mul_alpha(0xFFFFFFFFu, a));
    const float rx = W * 0.5f + 20;
    char t[64];
    save_when(SAVE_AUTO, t, sizeof t);
    ui_text(rx, y, UI_FONT_L, mul_alpha(C_TEXT, a), save_place(SAVE_AUTO));
    ui_text(rx, y + 46, UI_FONT_S, mul_alpha(C_DIM, a), t);
    if (old) ui_text_wrap(rx, y + 74, 440, UI_FONT_S, mul_alpha(C_DIM, a), TR(T_CONT_OLD));
    for (int i = 0; i < 2; i++) {
        const float by = y + th - 122 + i * 66;
        const bool on = i == s_screen_sel;
        ui_round(rx, by, 420, 54, 16, mul_alpha(on ? C_YELLOW : 0xFF2B3050u, a));
        ui_text_center(rx + 210, by + 12, UI_FONT_M, mul_alpha(on ? 0xFF14110Au : C_TEXT, a), TR(i ? T_CONT_NEW : old ? T_CONT_STAGE : T_CONT_YES));
    }
    const char *ok = TR(T_HINT_OK);
    float hx = (W - 33 - ui_text_width(UI_FONT_S, ok)) * 0.5f;
    draw_button_hint(hx, 610, 0xFF5BC236u, "A", ok, a);
}

extern "C" void menu_draw(uint32_t sw, uint32_t sh)
{
    const int failed = core_failed();
    const bool bord = g_cfg.borders && !s_screen && !failed && (g_rect_w < (float)sw - 1 || g_rect_h < (float)sh - 1);
    if (!s_open && !s_screen && s_toast_t <= 0 && !failed && !g_cfg.show_fps && !core_rewinding() && !bord) return;
    ui_begin(sw, sh);
    const float W = (float)sw, H = (float)sh;
    if (bord) draw_borders(W, H);
    if (g_cfg.show_fps && !s_open && !s_screen) {
        char t[24];
        snprintf(t, sizeof t, "%.0f FPS", (double)core_fps());
        ui_round(W - 146, H - 58, 100, 32, 10, 0xA0101424u);
        ui_text_center(W - 96, H - 54, UI_FONT_S, C_YELLOW, t);
    }
    if (core_rewinding()) {
        const char *t = TR(T_REWINDING);
        const float tw = ui_text_width(UI_FONT_M, t);
        ui_round(48, 32, tw + 84, 44, 14, 0xC0101424u);
        ui_shape(UI_SH_TRI_L, 62, 44, 18, 20, C_YELLOW);
        ui_shape(UI_SH_TRI_L, 80, 44, 18, 20, C_YELLOW);
        ui_text(108, 40, UI_FONT_M, C_TEXT, t);
    }
    if (s_screen && !failed) draw_screen(W, H);
    float a = s_open ? s_anim : 0.0f;
    if (failed && !s_open) {   /* sem ROM (ou o jogo parou): diz o que fazer em vez de uma tela preta */
        ui_rect_v(0, 0, W, H, 0xFF0B0E1Cu, 0xFF05060Cu);
        const float cw = 860, ch = 250, cx = (W - cw) * 0.5f, cy = (H - ch) * 0.5f;
        if (g_cfg.menu_art) ui_bg(BG_GOTHAM, W, H, 0, 0, W, H, 0xFF707070u, 0xFF404040u);
        ui_art(ART_LOGO + g_cfg.lang, W * 0.5f - k_art[ART_LOGO].w * 0.5f, 8, 0xFFFFFFFFu);
        ui_round(cx, cy, cw, ch, 22, C_PANEL);
        ui_rect(cx + 30, cy + 36, 5, 44, C_YELLOW);
        ui_text(cx + 52, cy + 38, UI_FONT_L, C_YELLOW, TR(failed == 1 ? T_NOROM : T_STOPPED));
        ui_text_wrap(cx + 52, cy + 108, cw - 104, UI_FONT_M, C_TEXT, TR(failed == 1 ? T_NOROM_D : T_STOPPED_D));
    }
    if (s_open) {
        const float e = 1.0f - (1.0f - a) * (1.0f - a);
        const float alpha = s_peek ? 0.0f : e;
        const float off = (1.0f - e) * 24.0f;

        const bool art = g_cfg.menu_art && k_tabs[s_tab].rows != k_rows_video;
        const int bg = bg_of(core_section());
        if (!s_peek && art) ui_bg(bg, W, H, 0, 0, W, H, mul_alpha(0xFFB8B8B8u, e), mul_alpha(0xFF909090u, e));
        else if (!s_peek) ui_rect_v(0, 0, W, H, mul_alpha(0xB0050710u, e), mul_alpha(0xD0050710u, e));

        const float PX = 70, PY = 34 + off, PW = W - 140, PH = H - 68;
        ui_shadow(PX, PY + 8, PW, PH, 36, mul_alpha(0xB0000000u, alpha));
        ui_round(PX, PY, PW, PH, 22, mul_alpha(C_PANEL, alpha));
        if (art) ui_bg(bg, W, H, PX, PY + 100, PW, PH - 200, mul_alpha(0x38FFFFFFu, alpha), mul_alpha(0x00FFFFFFu, alpha));
        /* cabecalho */
        ui_round(PX, PY, PW, 104, 22, mul_alpha(C_PANEL2, alpha));
        ui_rect(PX, PY + 70, PW, 34, mul_alpha(C_PANEL2, alpha));
        ui_rect_h(PX + 22, PY + 104, PW - 44, 3, mul_alpha(C_YELLOW, alpha), mul_alpha(0x00F2C230u, alpha));
        /* emblema */
        ui_art(ART_LOGO_S + g_cfg.lang, PX + 34, PY - 14, mul_alpha(0xFFFFFFFFu, alpha));
        ui_text(PX + 168, PY + 14, UI_FONT_XL, mul_alpha(C_TEXT, alpha), TR(T_TITLE));
        ui_text(PX + 170, PY + 76, UI_FONT_S, mul_alpha(C_DIM, alpha), TR(T_SUB));
        ui_text_right(PX + PW - 30, PY + 24, UI_FONT_M, mul_alpha(C_YELLOW, alpha), TR(T_BYLINE));
        ui_text_right(PX + PW - 30, PY + 58, UI_FONT_S, mul_alpha(C_DIM, alpha), "batmanrobin-pc · xsdk · Xenos");

        /* abas */
        const float TY = PY + 122, TH = 46;
        const float tabw = (PW - 176) / TAB_COUNT;
        ui_shape(UI_SH_TRI_L, PX + 28, TY + 13, 14, 20, mul_alpha(C_DIM, alpha));
        ui_shape(UI_SH_TRI_R, PX + PW - 42, TY + 13, 14, 20, mul_alpha(C_DIM, alpha));
        ui_text(PX + 50, TY + 10, UI_FONT_S, mul_alpha(C_DIM, alpha), "LB");
        ui_text_right(PX + PW - 50, TY + 10, UI_FONT_S, mul_alpha(C_DIM, alpha), "RB");
        for (int i = 0; i < TAB_COUNT; i++) {
            const float tx = PX + 88 + tabw * i;
            const bool act = i == s_tab;
            if (act) {
                ui_round(tx + 4, TY, tabw - 8, TH, 14, mul_alpha(0x30F2C230u, alpha));
                ui_rect(tx + 24, TY + TH - 4, tabw - 48, 4, mul_alpha(C_YELLOW, alpha));
            }
            ui_text_center(tx + tabw * 0.5f, TY + (TH - ui_line_height(UI_FONT_M)) * 0.5f - 2, UI_FONT_M,
                           mul_alpha(act ? C_YELLOW : C_DIM, alpha), TR(k_tabs[i].name));
        }
        ui_rect(PX + 22, TY + TH + 8, PW - 44, 1, mul_alpha(C_LINE, alpha));

        /* conteudo */
        const float CY = TY + TH + 18, ROWH = 46;
        const float CH = (PY + PH - 92) - CY;
        const int vis = (int)(CH / ROWH);
        const Tab &tab = k_tabs[s_tab];
        if (s_tab == TAB_CREDITS) {
            draw_credits(PX + 22, CY, PW - 44, CH, alpha);
        } else if (s_tab == TAB_SAVE) {
            if (!s_peek) draw_saves(PX + 22, CY, PW - 44, CH, alpha);
        } else if (tab.rows) {
            int &sel = s_sel[s_tab];
            int &sc = s_scroll[s_tab];
            if (sel < sc) sc = sel;
            if (sel >= sc + vis) sc = sel - vis + 1;
            if (sc < 0) sc = 0;
            for (int i = 0; i < vis && sc + i < tab.n; i++) {
                const Row &r = tab.rows[sc + i];
                draw_row(r, PX + 22, CY + i * ROWH, PW - 44 - 16, ROWH - 4, sc + i == sel, alpha);
            }
            if (tab.n > vis) {
                const float tr_h = vis * ROWH - 8;
                ui_round(PX + PW - 34, CY, 8, tr_h, 4, mul_alpha(0xFF2B3050u, alpha));
                const float th = tr_h * (float)vis / (float)tab.n;
                const float ty = (tr_h - th) * (float)sc / (float)(tab.n - vis);
                ui_round(PX + PW - 34, CY + ty, 8, th, 4, mul_alpha(C_YELLOW, alpha));
            }
        }

        /* rodape: descricao e botoes */
        const float FY = PY + PH - 84;
        ui_rect(PX + 22, FY - 16, PW - 44, 1, mul_alpha(C_LINE, alpha));
        if (tab.rows && s_toast_t <= 0) {      /* o aviso rapido usa a mesma linha */
            const Row &r = tab.rows[s_sel[s_tab]];
            const char *d = TR(r.desc);            /* uma linha no meio, ou duas */
            ui_text_wrap(PX + 34, FY + (ui_text_width(UI_FONT_S, d) > PW - 68 ? -11 : 3), PW - 68, UI_FONT_S, mul_alpha(C_DIM, alpha), d);
        }
        float hx = PX + 34;
        const float hy = PY + PH - 37;
        {   /* so as dicas que valem para o que esta marcado */
            const Row *cr = cur_row();
            const int ss = s_sel[TAB_SAVE];
            const bool full = save_info(ss)->state != SAVE_EMPTY;
            if (s_tab == TAB_SAVE) { if (full || ss != SAVE_AUTO) draw_button_hint(hx, hy, 0xFF5BC236u, "A", TR(full ? T_HINT_LOAD : T_HINT_SAVE), alpha); }
            else if (cr && cr->type == R_ACTION) draw_button_hint(hx, hy, 0xFF5BC236u, "A", TR(T_HINT_CHOOSE), alpha);
            else if (cr && (cr->type == R_CHOICE || cr->type == R_TOGGLE)) draw_button_hint(hx, hy, 0xFF5BC236u, "A", TR(T_HINT_CHANGE), alpha);
            draw_button_hint(hx, hy, 0xFFE0443Au, "B", TR(T_HINT_CLOSE), alpha);
            if (s_tab == TAB_SAVE) { if (full && ss != SAVE_AUTO) draw_button_hint(hx, hy, 0xFF3C82E6u, "X", TR(T_HINT_SAVE), alpha); }
            else if (cr && cr->val) draw_button_hint(hx, hy, 0xFF3C82E6u, "X", TR(T_HINT_RESET), alpha);
        }
        draw_button_hint(hx, hy, 0xFFF2C230u, "Y", TR(T_HINT_PEEK), alpha);
        ui_text_right(PX + PW - 34, hy + 3, UI_FONT_S, mul_alpha(C_DIM, alpha), "LB / RB  " "\xC2\xB7" "  D-pad");

        /* confirmacao */
        if (s_confirm) {
            ui_rect(0, 0, W, H, mul_alpha(0x90000000u, e));
            static const int qs[][2] = { { T_CONFIRM_RESTART, T_CONFIRM_RESTART_D }, { T_CONFIRM_DEFAULTS, -1 }, { T_CONFIRM_QUIT, T_CONFIRM_QUIT_D },
                                         { T_CONFIRM_LOAD, T_CONFIRM_LOAD_D }, { T_CONFIRM_OVER, T_CONFIRM_OVER_D }, { T_CONFIRM_NEED, T_CONFIRM_NEED_D } };
            const int *q = qs[s_confirm - 1];
            const float cw = 660;
            const float qh = ui_text_wrap_height(cw - 80, UI_FONT_L, TR(q[0])), dh = q[1] < 0 ? 0 : ui_text_wrap_height(cw - 80, UI_FONT_S, TR(q[1])) + 8;
            const float ch = 34 + qh + dh + 28 + 48 + 28, cx = (W - cw) * 0.5f, cy = (H - ch) * 0.5f;
            ui_shadow(cx, cy + 6, cw, ch, 30, 0xC0000000u);
            ui_round(cx, cy, cw, ch, 18, 0xFF171C33u);
            ui_rect(cx + 18, cy + 30, 4, qh, C_YELLOW);
            ui_art(ART_BAT, cx + cw * 0.5f - k_art[ART_BAT].w * 0.5f, cy - k_art[ART_BAT].h + 14, 0xFFFFFFFFu);
            ui_text_wrap(cx + 40, cy + 30, cw - 80, UI_FONT_L, C_TEXT, TR(q[0]));
            if (q[1] >= 0) ui_text_wrap(cx + 40, cy + 38 + qh, cw - 80, UI_FONT_S, mul_alpha(C_TEXT, 0.8f), TR(q[1]));
            for (int i = 0; i < 2; i++) {
                const float bx = cx + 120 + i * 230, by = cy + ch - 76, bw = 190, bh = 48;
                const bool on = s_confirm_sel == i;
                ui_round(bx, by, bw, bh, 14, on ? C_YELLOW : 0xFF2B3050u);
                ui_text_center(bx + bw * 0.5f, by + 10, UI_FONT_M, on ? 0xFF14110Au : C_TEXT, i == 0 ? TR(T_YES) : TR(T_NO));
            }
        }
    }

    /* aviso rapido */
    if (s_toast_t > 0) {
        float k = s_toast_t > 20 ? 1.0f : (float)s_toast_t / 20.0f;
        const float tw = ui_text_width(UI_FONT_M, s_toast) + 122;
        const float tx = (W - tw) * 0.5f, ty = H - 120;
        ui_shadow(tx, ty + 4, tw, 52, 20, mul_alpha(0xA0000000u, k));
        ui_round(tx, ty, tw, 52, 26, mul_alpha(0xF0171C33u, k));
        ui_art(ART_BAT_S, tx + 22, ty + 10, mul_alpha(0xFFFFFFFFu, k));
        ui_text(tx + 86, ty + 12, UI_FONT_M, mul_alpha(C_YELLOW, k), s_toast);
    }
    ui_end();
}
