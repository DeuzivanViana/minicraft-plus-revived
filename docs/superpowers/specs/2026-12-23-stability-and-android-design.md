# Estabilidade, desempenho e versão Android

Data: 2026-12-23. Estado: aprovado pelo Deuzivan em 2026-12-23.

## Objetivo

Deixar o port em C++ estável e fluido, corrigir bugs e falhas de segurança, e entregar um APK arm64 com interface de toque no
estilo do próprio jogo. O mesmo repositório passa a gerar a versão de PC e a de Android. Isso forma a base para o multiplayer e
os mods, que vêm depois.

## O que não muda

- Mecânicas, itens, receitas, mobs, textos, sprites, sons e telas do jogo original.
- O mundo que uma semente gera, dentro da variação que o jogo original já tem (a mesma semente já muda algumas escadas a cada vez).
- O formato dos saves. Mundos atuais abrem na nova versão, e o PC e o Android usam o mesmo formato.
- Os controles de teclado e de controle físico.

## Fora deste projeto

Multiplayer, mods novos, Windows, iPhone, tela em pé e publicação na Play Store. O editor de desenvolvedor continua só no PC.

## Fluidez

Medições em um servidor de 4 núcleos, sem placa de vídeo:

| Situação | Hoje | Causa |
| --- | --- | --- |
| Teleportar para longe | cerca de 1,1 s parado | até 49 pedaços do mapa gerados em um só tick |
| Andar para uma área nova | 0,14 a 0,2 s parado | uma fileira de pedaços gerada em um só tick |
| Salvar | 0,3 s com 137 pedaços, 0,6 s com 333 | regrava tudo o que foi explorado e redesenha a tela a cada arquivo |

**Geração do mapa.** O ruído, os biomas e os blocos de cada pedaço dependem só da semente e da posição, então vão para threads
de trabalho. A ligação das escadas, que usa os vizinhos e o andar de cima, continua na thread do jogo, com um limite de tempo por
tick e começando pelos pedaços mais próximos do jogador. O resultado precisa ser igual ao de hoje.

**Teleporte.** Se a área ao redor do destino ainda não existe, a transição de andar que o jogo já tem cobre a tela até ela
ficar pronta. O jogador nunca anda sobre um pedaço que ainda não foi gerado.

**Save.** O jogo copia para a memória só os pedaços alterados desde o último save, e outra thread grava os arquivos. Um segundo
save pedido durante a gravação espera o primeiro. Sair do mundo ou fechar o jogo espera a gravação terminar. A tela não é mais
redesenhada a cada arquivo; a tela de carregamento continua mostrando o progresso.

**Resto.** Busca de blocos por nome, criação repetida de objetos a cada quadro e pausas do coletor de memória são medidas antes
e depois. Só entra o que mostrar ganho.

**Meta:** no PC e no celular, nenhum tick acima de 16 ms ao andar ou ao salvar. Ao teleportar, a tela continua animando.

## Segurança dos saves e bugs

- Cada arquivo é gravado com outro nome e só então substitui o antigo. O índice do andar é gravado por último. Se o jogo fechar
  no meio, o mundo abre com o save anterior ou com o novo, arquivo por arquivo, e nunca com um arquivo pela metade.
- Se a gravação falhar, por exemplo por falta de espaço, o jogador vê um aviso e os arquivos antigos ficam.
- Apagar um mundo passa a apagar também as pastas dos andares.
- Nomes de mundo como `..` são recusados, e apagar nunca sai da pasta de saves.
- Arquivos que vêm de fora (saves, pacotes de recursos, skins e imagens) têm limites de tamanho e dão erro em vez de fechar o jogo.
- A revisão completa do código usa os detectores de erro de memória e de concorrência do clang. Cada correção ganha um teste
  que falhava antes.
- Um bug que também existe no original em Java e muda a mecânica **não é corrigido**: entra em uma lista para o Deuzivan decidir.

## Interface de toque

Botões desenhados com a moldura, a fonte e os ícones do jogo. A tela fica sempre deitada, em tela inteira.

| Botão | Ação do jogo |
| --- | --- |
| Direcional | andar, com diagonais; nos menus, mover o cursor |
| Botão grande com o item na mão | atacar e usar; nos menus, confirmar |
| Baú | inventário |
| Bancada | fabricação |
| Pegar | pegar móveis e tochas |
| Soltar | toque solta um item, segurar solta a pilha |
| Pausa | pausar; nos menus, voltar |

Segurar o direcional e atacar ao mesmo tempo funciona. Nos menus, tocar em uma linha a seleciona, tocar de novo confirma, e
arrastar rola a lista. Campos de texto abrem o teclado do celular. Com um controle físico em uso, os botões somem, e voltam
no próximo toque na tela. As dicas de tecla mostram o nome do botão da tela.

Novas opções, visíveis só em aparelhos com toque, na tela de opções do jogo:

- **Tela:** *Painéis laterais* (padrão) ou *Tela cheia*, trocável a qualquer momento, também na pausa.
  - Painéis laterais: mostra exatamente a mesma área do PC. Se faltar largura para os botões, o jogo encolhe em vez de ser coberto.
  - Tela cheia: a altura visível é a mesma do PC e a largura cresce até o formato do celular. Os botões ficam transparentes por
    cima. As distâncias em que os mobs aparecem e agem não mudam.
- **Margem dos botões:** distância entre os botões e as bordas, de 0 a 40 pixels do jogo, de 2 em 2, com padrão 4. Vale para os dois
  modos e a mudança aparece na hora, com os botões visíveis. O recorte da câmera é somado automaticamente.

## Android

- arm64, Android 7 ou mais novo. O teste é um APK instalado por fora da loja.
- O jogo salva ao ir para segundo plano, porque o Android pode fechá-lo a qualquer momento. Ao voltar, abre pausado.
- O som para em segundo plano. O botão voltar do Android faz o mesmo que a pausa.
- Os mundos ficam na pasta do aplicativo. Desinstalar apaga os mundos.
- O aplicativo não pede nenhuma permissão, nem internet. Por isso, o aviso de versão nova não aparece no Android.
- Os APKs de teste usam sempre a mesma chave, guardada fora do repositório, para atualizar sem perder os mundos.

## Organização do repositório

| Pasta | Conteúdo |
| --- | --- |
| `src/minicraft` | o jogo, igual nas duas versões |
| `src/platform` | janela, som, arquivos e entrada |
| `src/minicraft/touch` | a interface de toque |
| `platforms/desktop` | empacotamento de PC |
| `platforms/android` | projeto Gradle do APK |
| `tests` | testes automáticos |

Um comando gera cada versão, descrito no README. O GitHub Actions gera o pacote de Linux e o APK em cada mudança e roda os testes.
Código, comentários e README continuam em inglês.

## Abordagens consideradas

| Decisão | Opções | Escolha |
| --- | --- | --- |
| Travamentos | só otimizar; dividir em vários ticks; threads para o cálculo | threads, com o restante dividido por tick. As outras duas, sozinhas, deixam a travada ou uma espera longa no teleporte |
| Thread da geração | tudo em segundo plano; só o cálculo puro | só o cálculo puro. Mover tudo faria o mapa depender da ordem das threads |
| Tela do celular | painéis; tela cheia | as duas, com opção (pedido do Deuzivan) |
| PC e Android | um projeto; dois projetos | um projeto, para não ficarem diferentes |

A ordem (APK primeiro, multiplayer depois) e a opção de margem são decisões do Deuzivan. As demais são propostas.

## Como saber que está pronto

1. Um teste compara mapas gerados antes e depois da mudança, com as mesmas sementes e a mesma sequência aleatória, e eles são iguais.
2. As medições da tabela acima são refeitas e atingem a meta.
3. Um teste interrompe o save em vários pontos e o mundo sempre abre.
4. Um mundo salvo pela versão atual abre na nova.
5. O APK roda em um emulador, se o ambiente permitir, e no celular do Deuzivan. O teste no celular real é o que vale.

## Ordem do trabalho

1. Testes de comparação e medição. 2. Geração, save e desempenho. 3. Revisão de bugs e segurança.
4. Android e toque. 5. Organização, README e GitHub Actions. 6. Entrega do APK.
