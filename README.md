# Gambito · ESP32

Motor de xadrez neural para o ESP32. O navegador cuida das regras e do tabuleiro, e a placa escolhe os lances das pretas via USB. Funciona offline com os pesos incluídos.

**[Jogar agora](https://luancesarcode.github.io/gambito-esp32/) · [Treino e resultados da v4](docs/v4.md) · [Partida na placa](bench/placa.pgn) · [Firmware](firmware/src)**

![Tabuleiro do Gambito](docs/usb.png)

## Como jogar

Com o projeto baixado e o firmware instalado, siga os passos abaixo.

Abra o [Gambito online](https://luancesarcode.github.io/gambito-esp32/) ou o arquivo [index.html](index.html) em um navegador com suporte a Web Serial. Você joga de brancas contra o ESP32. Para começar, clique em **ESP32 offline**, escolha **Conectar USB** e selecione o CP2102. A conexão é confirmada pelo firmware. Clique no indicador conectado para ver a memória livre ou desconectar. O acesso à porta precisa estar liberado para o usuário do navegador.

Para instalar o firmware pela primeira vez, veja [Firmware e protocolo](#firmware-e-protocolo).

## Partidas

O relógio da barra lateral abre as partidas salvas neste navegador. Cada lance atualiza o PGN, inclusive após desfazer. O arquivo fica no armazenamento local do navegador, vinculado ao endereço usado para abrir a página. Não há sincronização. Exporte antes de limpar os dados ou mudar de navegador. Ao recarregar, a partida anterior fica arquivada e o tabuleiro volta à posição inicial.

O [arquivo do primeiro treino](train/treino-32-160.pgn) contém 160 registros. O gerador escolhe capturas, evita peças atacadas e introduz aleatoriedade. Interrompe aos 140 meios-lances, com 118 registros sem resultado final marcados com asterisco. Todas as posições são avaliadas independentemente do resultado.

## [Motor v4, treino e rating interno](docs/v4.md)

A interface reconhece as versões 1 a 4. O rating aparece junto às pretas.

## Treino da versão 1 no PC

Execute na raiz com Python 3.12 e uv. A última etapa de treino substitui firmware/src/model.h. Para gerar um novo conjunto, altere a semente ou o número de partidas. Se o PGN já existir, ele será reutilizado.

    uv venv .venv
    uv pip install -r requirements.txt
    OPENBLAS_NUM_THREADS=1 .venv/bin/python train/train.py --games 160 --seed 32

Para treinar com partidas exportadas pelo site, use um PGN com pelo menos duas partidas com lances de ambos os lados.

    OPENBLAS_NUM_THREADS=1 .venv/bin/python train/train.py --pgn minhas-partidas.pgn

A rede de 768 entradas binárias (peça, cor e casa), 16 neurônios ReLU e uma saída aprende uma correção ao valor do material. O alvo usa regras próprias de centralização e avanço. A cada dois meios-lances o treino inclui a posição e sua inversão de cores com espelhamento vertical. A validação usa as últimas 16 das 160 partidas originais. Em 30 épocas o erro absoluto médio caiu de 0,382 para 0,091 peão frente à fórmula. Isso mede a aproximação da fórmula. Não estima Elo nem aprende diretamente a imitar os lances de quem jogou.

## Firmware e protocolo

Prepare o ambiente com `uv venv .venv` e `uv pip install -r requirements.txt`. Os pesos da v4 estão incluídos. A gravação substitui o programa atual da placa.

    .venv/bin/pio run -d firmware
    .venv/bin/pio run -d firmware -t upload --upload-port /dev/ttyUSB0
    .venv/bin/python firmware/test_usb.py /dev/ttyUSB0

O segundo comando substitui o firmware. Feche a conexão do navegador antes de usar a porta no terminal. A compilação incorpora os pesos e dispensa PSRAM. Guarde a cópia da flash em backup/ em local privado. Ela pode conter configurações pessoais.

A 115200 baud, HELLO retorna CASA32, versão, heap livre e maior bloco em bytes. Nas versões 3 e 4, GO recebe o identificador, o número de meios-lances e as casas da FEN atual. Cada linha contém lance UCI, indicador M (mate), D (empate) ou N (normal). END retorna BEST, identificador e lance. O navegador usa chess.js para gerar e validar os lances. Nas versões 3 e 4 o ESP32 classifica os candidatos com atenção neural. Sem conexão, a partida fica pausada até a reconexão.

## Créditos

O conjunto ativo em assets/classic foi redesenhado a partir da captura fornecida do Chess.com. O cavalo da marca e as peças alternativas estão em assets/. A biblioteca [chess.js 1.4.0](https://github.com/jhlywa/chess.js) mantém sua [licença BSD-2-Clause](assets/chess.LICENSE).
