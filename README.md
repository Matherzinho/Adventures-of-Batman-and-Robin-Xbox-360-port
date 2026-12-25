# The Adventures of Batman & Robin para Xbox 360

**Português** · [English](README.en.md) · [Español](README.es.md)

Port não oficial de **The Adventures of Batman & Robin** (Sega Mega Drive, 1995) para Xbox 360 com RGH ou JTAG. Feito por
**Matherzin / Lil Matt** sobre o [batmanrobin-pc](https://github.com/crabsmack/batmanrobin-pc), de crabsmack.

Não é um emulador rodando a ROM: o código do jogo foi reescrito em C e compilado para o processador do 360. A ROM entra só
para fornecer gráficos, sons e fases.

| | |
|---|---|
| ![Briga na rua em Gotham, em 16:9](docs/img/rua.jpg) | ![Luta em cima dos caminhões](docs/img/desfile.jpg) |
| ![Floresta de cogumelos](docs/img/cogumelos.jpg) | ![Salão das cartas](docs/img/cartas.jpg) |
| ![Chefe voador nas nuvens](docs/img/nave.jpg) | ![Fase do Chapeleiro Louco](docs/img/chapeleiro.jpg) |

*Capturas feitas em um Xbox 360, com o contador de FPS ligado.*

> [!IMPORTANT]
> Este repositório **não tem a ROM**. Você precisa da sua própria cópia do cartucho americano.

## O que o port traz

- **Widescreen de verdade.** O jogo desenha além das bordas do 4:3. Dá para jogar em 16:9 estendido, em 16:9 com as regras do
  original ou em 4:3. Algumas telas feitas para 4:3 mantêm as laterais pretas.
- **Sem limite de sprites**, então os personagens não piscam quando a tela enche.
- **Três idiomas** no menu e nos textos do jogo: português do Brasil, inglês e espanhol. A troca é na hora, e o logo muda junto.
- **Jogos salvos.** Quatro espaços, um automático e um de save rápido, com miniatura. Ao ligar, o jogo pergunta se você quer
  continuar de onde parou.
- **Rebobinar** até 12 segundos segurando LT.
- **Imagem.** Estilos prontos (nítido, TV de tubo, fliperama, LCD e suave) ou ajuste manual: filtros, pixel quadrado, escala
  inteira, scanlines, máscara, curvatura e cores.
- **Som.** Volume separado para música e efeitos. A música tem canais próprios, e os efeitos não cortam mais as notas.
- **Dificuldade ajustável.** Dano recebido de 0 a 200% e número de fichas, até infinitas. O padrão é o jogo original.
- **Reduzir clarões.** Escurece os clarões repentinos da tela toda, para quem se incomoda com luz piscando. Diminui, mas não
  elimina: **não é proteção médica**.
- **Ajustes do jogo.** Fase inicial, vidas (até infinitas), nível da arma e o que acontece com ela quando você perde uma vida.
- **Controles.** Mapeamento de cada botão, vibração, repetição automática e dois jogadores. O jogo pausa se o controle desconectar.

| Escolha de idioma | Menu |
|---|---|
| ![Tela de escolha de idioma](docs/img/idioma.jpg) | ![Aba de vídeo do menu](docs/img/menu-pt.jpg) |

*As duas imagens do menu foram feitas em emulador.*

## Como rodar no Xbox 360

### 1. O que você precisa

- Um Xbox 360 com **RGH ou JTAG** e uma dashboard como a Aurora ou a Freestyle Dash. Não funciona em console bloqueado.
- O arquivo `batman360.xex`. Baixe na página de [Releases](../../releases). Se ainda não houver uma versão publicada, compile
  com as instruções [mais abaixo](#como-compilar).
- A sua ROM **americana (USA)** do jogo, de 2 MB, com este SHA-1:

  ```
  1da4b3fc92a6572e70d748ebad346aeb291f89f3
  ```

  Para conferir no Windows, abra o PowerShell na pasta da ROM (troque o nome pelo do seu arquivo):

  ```powershell
  Get-FileHash -Algorithm SHA1 "batman.md"
  ```

  As versões europeia e japonesa não servem. O nome do arquivo não importa, desde que termine em `.md`, `.bin`, `.gen` ou `.smd`.

### 2. Monte a pasta

No computador, crie uma pasta chamada `Batman360` e coloque dentro:

```
Batman360\
├── batman360.xex      o port
├── batman.md          a sua ROM
└── batman_es.ips      opcional: tradução para o espanhol
```

O português já vem no port. Para os textos do jogo em espanhol, use o patch da
[Traducciones Wave](https://traduccioneswave.blogspot.com) com o nome `batman_es.ips`. **Não aplique o patch na ROM**: o port faz
isso na memória, e a ROM precisa continuar original.

### 3. Copie para o console

Copie a pasta inteira para o HD interno ou para um pendrive ou HD USB que o console reconheça. Um exemplo:

```
Hdd1:\Games\Batman360\
```

A pasta precisa permitir gravação, porque os jogos salvos e as opções ficam nela.

### 4. Abra o jogo

- **Pela Aurora:** adicione a pasta onde você guarda os jogos à lista de caminhos de conteúdo, nas configurações, e mande
  escanear. Se já costuma usar `Hdd1:\Games\`, basta escanear de novo.
- **Pelo gerenciador de arquivos** da dashboard: entre na pasta e abra `batman360.xex`.

Na primeira vez, escolha o idioma com o direcional e confirme com **A**. Pronto.

### 5. Controles

| Xbox 360 | No jogo |
|---|---|
| Direcional ou analógico esquerdo | Andar |
| X / A / B | Botões A / B / C do Mega Drive |
| Start | Start (pausa) |
| **Back** | Abre o menu do port |
| Segurar **LT** | Rebobina |
| **RT + RB** | Save rápido |
| **RT + LB** | Carrega o save rápido |

Tudo pode ser trocado na aba Controles. LT e RT perdem o atalho se você usar esses gatilhos como botão do jogo.

### Se algo der errado

| O que acontece | O que fazer |
|---|---|
| O jogo avisa que não achou a ROM | Confira o SHA-1 e se a ROM está na mesma pasta do `.xex`. As subpastas `rom` e `roms` também servem |
| O espanhol não aparece nos textos do jogo | O patch precisa se chamar `batman_es.ips` e estar ao lado do `.xex` |
| As opções ou os saves não ficam guardados | A pasta precisa permitir gravação e o disco precisa ter espaço livre |
| A imagem está esticada ou cortada | No menu, aba Vídeo, mude "Proporção da tela" |
| Quer voltar tudo ao padrão | Apague `batman360.ini`. Os jogos salvos ficam em `saves\` e não são afetados |
| O jogo fecha ou trava | Abra uma [issue](../../issues) com o arquivo `batman360.log`, que fica na mesma pasta |

## Situação do port

O port é jogável e ainda está em desenvolvimento.

- **Desempenho:** a meta é 60 fps constantes. Os 23 pontos de início foram medidos em um Xbox 360 por cinco minutos cada, e nenhuma
  imagem foi perdida durante o jogo. O quadro mais lento fica na entrada da última fase: 17,8 ms, para um limite de 16,7 ms, sem
  repetir imagem na TV. As telas de carregamento seguram a imagem por alguns quadros. Com dois jogadores, duas fases foram medidas.
- **Falta conferir:** uma partida completa, do começo aos créditos, no console.

### Como a fidelidade foi conferida

A referência é o [TAS de EZGames69](https://tasvideos.org/6248M), uma gravação de comandos que termina o jogo inteiro.

- **No projeto base:** crabsmack usou o TAS para comparar a recompilação do jogo com um emulador de referência nos seus **130.772
  quadros**. O C escrito à mão foi depois comparado com essa recompilação. Os detalhes estão no
  [repositório dele](https://github.com/crabsmack/batmanrobin-pc).
- **Neste port:** a mesma gravação foi tocada no código do Xbox 360, em emulador e em 4:3. A memória de vídeo acompanhou o original
  pelos primeiros **5.114 quadros**, com uma diferença isolada de um quadro. Depois disso as partidas se separam. O TAS depende
  dos atrasos do Mega Drive, que o port não tem e que precisaram ser imitados na comparação. O jogo completo, portanto, **não**
  foi conferido quadro a quadro no 360.

## Como compilar

Use Linux ou WSL (testado no Debian).

**1. Ferramentas**

```bash
sudo apt install build-essential bison flex texinfo libgmp-dev libmpfr-dev libmpc-dev \
    curl xz-utils patch python3 cmake ninja-build git
```

**2. xsdk.** Instale em `~/xsdk` seguindo o
[guia oficial](https://github.com/xenosworks/xsdk/blob/main/docs/GETTING_STARTED.md), até a parte do glslang-xenon, e compile-o. A
versão usada aqui é a `2c4599b31066efcf67be099673287fbec786ef14`.

**3. O port**

```bash
git clone https://github.com/Matherzinho/Adventures-of-Batman-and-Robin-Xbox-360-port.git
cd Adventures-of-Batman-and-Robin-Xbox-360-port
./setup.sh    # baixa o port de PC e o motor nas versões certas e aplica os patches
./build.sh    # gera ~/b360/build/batman360.xex
```

Para usar outras pastas, defina `B360` (trabalho) e `XSDK`. A ROM não é necessária para compilar.

| Pasta | Conteúdo |
|---|---|
| `platform/xbox360/` | O código do Xbox 360: vídeo, filtros, menu, som, controles, saves e shaders |
| `patches/` | As mudanças no port de PC e no motor |
| `tools/` | Geradores da fonte e das artes do menu |
| `LICENSES/` | As licenças de tudo que o port usa |

## Capas

| Capa em português | Capa em inglês | Capa em espanhol |
|---|---|---|
| ![](docs/capas/capa-pt.jpg) | ![](docs/capas/capa-en.jpg) | ![](docs/capas/capa-es.jpg) |

Prontas para imprimir. Clique para abrir no tamanho original.

## Créditos

**Port para Xbox 360:** Matherzin / Lil Matt, incluindo menu, filtros, otimização, textos em português do Brasil, logo e artes do menu.

Este port só existe por causa do trabalho destas pessoas:

| Quem | O quê |
|---|---|
| **[crabsmack](https://github.com/crabsmack)** | [batmanrobin-pc](https://github.com/crabsmack/batmanrobin-pc), a base de tudo: a decompilação, o port nativo, o widescreen e as melhorias |
| **[Matthew Stan (mstan)](https://github.com/mstan)** | [segagenesisrecomp](https://github.com/mstan/segagenesisrecomp), o recompilador e motor, e os núcleos m68k-recomp-core e z80-recomp-core |
| **[xenosworks](https://github.com/xenosworks) / Mena** | [xsdk](https://github.com/xenosworks/xsdk), o SDK que permite compilar para o Xbox 360, e glslang-xenon |
| **[Aaron Giles](https://github.com/aaronsgiles)** | [ymfm](https://github.com/aaronsgiles/ymfm), o som do YM2612 |
| **[superzazu](https://github.com/superzazu)** | [z80](https://github.com/superzazu/z80), o processador de som |
| **[Clownacy](https://github.com/Clownacy)** | [clowncommon](https://github.com/Clownacy/clowncommon) |
| **[Eduardo Bart](https://github.com/edubart)** | [minicoro](https://github.com/edubart/minicoro), a ideia da fibra do jogo |
| **EZGames69** e **[TASVideos](https://tasvideos.org/6248M)** | O TAS usado como referência |
| **Traducciones Wave** | A tradução para o espanhol |
| **free60.org / libxenon** e **Xenia** | Código e pesquisa sobre o Xbox 360 usados no xsdk |
| **Google** | A fonte Roboto |
| **Clockwork Tortoise** e **Sega** | O jogo original, de 1995 |

## Licença e aviso legal

O código do Xbox 360 deste repositório é [MIT](LICENSE). O motor usa a licença
[PolyForm Noncommercial](LICENSES/segagenesisrecomp-PolyForm-Noncommercial-1.0.0.md), então **o port não pode ser usado
comercialmente**: não venda o jogo compilado nem consoles com ele instalado. A lista completa está em
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Batman, Robin e todos os personagens pertencem à DC Comics e à Warner Bros. Este é um projeto de fã, sem ligação com Sega, Warner
Bros., DC ou Clockwork Tortoise.
