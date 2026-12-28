# Bekadrez v3
Esta página registra a versão anterior. Para treinar e testar a versão atual, consulte o [guia da v4](v4.md). Os arquivos da v3 estão preservados em bench/v3.


O PC treina a rede. Na partida, chess.js valida as regras, fornece os lances UCI e marca mates e empates. O ESP32 recebe as casas da posição atual, aplica localmente os lances e seleciona uma resposta. Não precisa de rede, livro ou Stockfish durante o jogo. A versão atual precisa do navegador para a lista legal.

## Como funciona

Cada lance é um vetor de 64 características. Inclui material, ataques e defesas, segurança do rei, peões e mobilidade. Um bloco de atenção de uma cabeça compara os candidatos em paralelo. As projeções de consulta e chave têm quatro canais cada e a de valor tem oito. O resultado é concatenado às entradas e passa por uma camada ReLU de 64 unidades e uma saída linear. São 5696 pesos float32. Não há busca recursiva. Mates imediatos têm prioridade. O firmware desconta dois pontos de logit em empates, o que pode fazê-lo deixar escapar um empate salvador.

Nos primeiros 16 meios-lances cada pontuação recebe um acréscimo pseudoaleatório entre 0 e 0,35. Assim um lance distante mais de 0,35 do melhor não pode superá-lo. Depois o motor escolhe a maior pontuação. O atraso de três segundos no navegador é deliberado. A indicação em milissegundos no rodapé mede a seleção após END, excluindo transmissão e preparação das características.

## Treino reproduzível

Use a raiz do projeto com g++, Python e as dependências de requirements.txt. Os PGNs incluídos permitem repetir o treino sem instalar Stockfish. Regerar pesos substitui firmware/src/weights.h. O script train/train.py é da primeira versão.

    OPENBLAS_NUM_THREADS=1 .venv/bin/python train/data.py
    OPENBLAS_NUM_THREADS=1 .venv/bin/python train/policy.py
    .venv/bin/python bench/check.py
    .venv/bin/pio run -d firmware

Os geradores bench/v2/teacher.py e train/teacher.py aceitam o caminho do Stockfish 15.1 como argumento. Executá-los substitui respectivamente train/policy.pgn e train/advanced.pgn. São 260 e 900 partidas de até 120 meios-lances, com o avaliador tradicional e limites de 1600 e 4200 nós. Lances aleatórios marcados skip diversificam as posições e ficam fora dos alvos. Não há resultado inventado em partidas truncadas. Posições com um único lance ou mais de 64 lances são omitidas no treino. A inferência aceita até 218.

Foram avaliados 2.881.014 candidatos em 101.177 posições. As últimas 90 partidas ficaram separadas, com 8220 posições de validação usadas para escolher a época 7 de 10. A primeira escolha coincidiu com o professor em 37,86% delas. Isso não mede rating. A reconstrução de 64.466 posições foi conferida contra python-chess, incluindo roque, promoção e en passant.

## Torneio local

O teste usa a implementação C++ no PC e python-chess para as regras. Cada par começa com seis meios-lances legais aleatórios iguais e troca de cores. A v1 foi adaptada para ambos os lados. Empates por terceira repetição, 50 lances ou limite de 240 meios-lances. A ordem de lances e a precisão de cálculo podem divergir entre PC e placa.

| Confronto | Vitórias | Empates | Derrotas | Pontuação |
|---|---:|---:|---:|---:|
| [v3 × v1](../bench/v3base.pgn) |371|27|2|96,13%|
| [v2 × v1](../bench/final.pgn) |346|51|3|92,88%|
| [v3 × v2](../bench/v3.pgn) |264|58|78|73,25%|
| [v3 × v2 em 40 aberturas selecionadas](../bench/classic.pgn) |54|16|10|77,50%|
| [v3 × v3 sem variação](../bench/style.pgn) |178|48|174|50,50%|

A v1 vale 1000 por convenção. O desempenho contra ela é 1000 + 400 log10(p/(1−p)), com p igual à fração de pontos. V2 e v3 enfrentaram a referência em conjuntos diferentes. A estimativa da v3 é 1558, intervalo de 95% de 1503 a 1628 por reamostragem de pares. O placar quase perfeito contra a v1 torna essa comparação imprecisa. No confronto direto v3 × v2 a vantagem foi de 175 pontos (143 a 209). São estimativas independentes, não uma escala calibrada com humanos. Não há rating FIDE, Chess.com ou Lichess.

    g++ -O3 -shared -fPIC bench/engine.cpp -o bench/engine.so
    .venv/bin/python bench/match.py .35 -2 200 bench/repeticao.pgn
    .venv/bin/python bench/report.py bench/repeticao.pgn

O segundo argumento -2 escolhe v2, -1 escolhe v1 e 0 escolhe v3 determinística. Use classic como último argumento para a lista de aberturas. Para gravar na placa Bekadrez já identificada, desconecte a porta no navegador e execute firmware/instalar.sh. Recarregue a página e conecte novamente. A atualização substitui o firmware.
