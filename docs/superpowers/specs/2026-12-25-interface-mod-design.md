# Interface feita por mod, chat e recarga (etapa 4 de 4)

Data: 2026-12-25. Estado: aprovado pelo Deuzivan. As escolhas marcadas com (c) são do Claude e podem mudar.

![Proposta: inventário, fabricação e chat](images/2026-12-25-interface-mod.png)

## Objetivo

Provar que um mod consegue reinventar a interface inteira sem tocar no jogo original. O mod `Interface+` (c) deixa tudo mais organizado com o
mesmo visual pixelado, e traz chat e comandos. Ligar ou desligar um mod passa a valer na hora.

A medida de sucesso: com um mundo aberto, ligar o `Interface+` na tela Mods, usar a janela nova, conversar com um convidado, dar um item com um
comando, desligar o mod e ver as telas originais de volta, sem reiniciar e sem perder nada.

## Decisões do Deuzivan

- Inventário em grade, fabricação, missões e conquistas ficam em abas de uma janela única, com o visual atual. Sem barra rápida.
- O mod é feito em Luau, com peças prontas que o jogo oferece.
- O chat serve para conversar no multiplayer e para executar comandos.
- O editor ImGui é sempre compilado com o projeto e se liga na tela Mods como "Modo Desenvolvedor".
- Ligar um mod recarrega o necessário, sem reiniciar.
- O foco são os mods. A base do jogo não muda.
- Por enquanto tudo fica em inglês, no código e nos textos do mod. O português vem depois.

## O que não pode acontecer

- O jogo sem mods mudar. Ele só ganha pontos de encaixe, a opção Mods também no menu de um mundo aberto (c) e o Modo Desenvolvedor desligado.
- Um mod prender o jogador numa tela. EXIT sempre fecha uma tela de mod, e as telas Mods e de avisos nunca podem ser trocadas.
- Uma recarga perder parte de um mundo.
- Um convidado usar comandos do anfitrião.

## Abordagens consideradas

| Opção | Vantagem | Desvantagem |
| --- | --- | --- |
| **Luau com peças prontas** (escolha do Deuzivan) | Um `.zip` comum; toque, controle, rolagem e multiplayer resolvidos uma vez, para todos os mods | Mais trabalho no jogo |
| Luau desenhando tudo | Liberdade total | Cada mod refaz toque, controle e rolagem |
| C++ dentro do jogo | Pronto antes | Não se instala, e outros mods não ganham nada |

## Entregas

1. **Recarga e Modo Desenvolvedor.** Base das outras, porque acelera a criação do resto.
2. **Peças de interface, `Interface+`, chat e comandos.**
3. **Geração de mundo e regras**, que completam a etapa 4. Terão um desenho próprio depois da entrega 2.

Este documento cobre as entregas 1 e 2.

## 1. Recarga

O jogo lembra como estavam as listas de blocos, itens, receitas, criaturas, nomes e texturas antes do primeiro mod. Recarregar é voltar a esse
ponto e carregar de novo os mods ligados.

| Situação | O que acontece |
| --- | --- |
| Na tela de título | Recarrega na hora |
| Mundo aberto, mod só com interface e comandos | Troca só os scripts dele, com o mundo aberto |
| Mundo aberto, mod com itens, blocos ou criaturas | Salva, fecha, recarrega e reabre o mundo no mesmo lugar |
| Há convidados e o mundo precisa reabrir | Avisa e pede confirmação; eles são desconectados e podem voltar |

- Se o save falhar, a recarga é cancelada e o mundo continua aberto.
- A recarga espera as gravações e a geração de terreno terminarem, porque elas usam as mesmas listas.
- Um mod com erro fica desligado com a mensagem de hoje. O que era dele no mundo fica guardado, como a etapa 1 já faz.
- A tela Mods ganha "Recarregar", para quem trocou arquivos na pasta. As mudanças feitas na tela valem ao sair dela, de uma vez só (c).
- A memória dos scripts antigos é liberada.

## 2. Modo Desenvolvedor

- `mods/dev` passa a ser compilado por padrão no PC. No Android fica fora por enquanto (c), porque depende de mouse e teclado.
- Aparece na tela Mods, separado dos mods instalados. Vem desligado (c), e a escolha fica salva.
- Desligado: F10 não faz nada e nenhum código do editor roda. Ligado: F10 abre tudo o que o editor já tem.
- Desligar desfaz o que ele alterou no funcionamento, como modo deus, velocidade e pausa.
- Painel novo "Mods": lista, erros com arquivo e linha, "Recarregar" e recarga automática quando um arquivo de um mod muda, desligada no início.
- O jogo continua sem conhecer o editor: um mod compilado passa a ter nome, descrição, `start` e `stop`, e a tela lista os que existirem.

## 3. Peças de interface para mods

A API passa para a versão 3. Mods das versões 1 e 2 funcionam sem mudança. `mod.json` ganha `"interface": "<script>"` e `"keys"`, uma lista de
até 8 teclas com nome e tecla padrão, que o jogador pode mudar na tela de teclas.

Uma vez por tick, o jogo chama a função da tela aberta para o jogador que a vê. Ela descreve o que existe, e o jogo guarda, desenha e cuida do
foco. Desenhar nunca executa scripts.

    function inventory(ui, player)
      ui:window("Inventário")
      local index = ui:grid("items", player:items(), 9)
      if ui:pressed("SELECT") then player:hold(index) end
    end

| Peça | Uso |
| --- | --- |
| Janela, abas, colunas, separador | organizar |
| Texto, ícone de item, barra | mostrar |
| Botão, lista, grade, campo de texto | agir; devolvem o que foi escolhido |
| Dicas de teclas | mostram a tecla certa: teclado, controle ou botão de toque |

- Setas, controle, toque e mouse funcionam em todas as peças. O mouse só age nas telas de mods (c).
- Um mod pode **trocar** as telas de inventário, fabricação, baú, missões e conquistas, e **criar** telas próprias.
- Nos menus de título, jogar, pausa e opções, o mod só **organiza**: diz grupos e ordem. As ações continuam sendo do jogo, e o que o mod não
  citar vai para o fim. Assim, uma opção nova do jogo nunca some.
- As telas com formulários, como novo mundo, aparência, teclas e pacotes, continuam as do jogo (c).
- No HUD, o mod pode esconder e mover as partes do jogo e acrescentar as suas.
- Ações como segurar, soltar, guardar e fabricar são pedidas ao jogo, que confere tudo de novo. Um script não cria itens pela interface.
- Dois mods na mesma tela: vale o primeiro pelo nome do arquivo, e a tela Mods avisa.
- Erro num script de interface: a tela original abre no lugar e o jogador é avisado. Os scripts daquele mod param, como hoje.

## 4. O mod `Interface+`

Fica em `mods/interface`, é entregue também como `.zip` e serve de exemplo da API.

- **Inventário:** grade de 9 colunas com quantidades, o item escolhido com nome, dano e uso, a armadura vestida e os efeitos. No criativo, uma
  segunda grade com todos os itens.
- **Fabricar:** grade de receitas com o que falta em escuro, custo com "tem/precisa", busca e o filtro "só o que dá para fazer".
- **Missões** e **Conquistas:** lista com progresso à esquerda e detalhes à direita. Convidados não veem a aba de conquistas, que são só
  do anfitrião.
- Bancadas abrem a mesma janela só com as receitas delas. Baús mostram as duas grades lado a lado, com um atalho para guardar tudo que já existe
  no baú.
- As abas trocam com PAGE-UP e PAGE-DOWN, com toque ou com os gatilhos do controle.
- **Pausa, opções e título:** itens em grupos, como Mundo, Multiplayer, Som e imagem, Controles e Mods.
- **HUD:** o mesmo de hoje, com barra de uso no item da mão. Avisos curtos passam para as mensagens do chat.

## 5. Chat e comandos

- **T** abre o chat e **/** abre já com a barra (c). As últimas mensagens aparecem por alguns segundos sobre o jogo. O mundo não pausa enquanto há
  convidados.
- Só quem hospeda precisa do mod, porque o convidado recebe a imagem pronta. As teclas de mods entram no protocolo da rede, que muda de versão:
  todos precisam da mesma versão do jogo, como já é exigido.
- Mensagens têm até 200 caracteres. Há um limite por segundo e por pessoa, cores e controles são retirados, e nada é salvo no mundo.
- Um mod registra comandos com nome, ajuda, ação e quem pode usar. **Quem confere a permissão é o jogo.**

| Quem | Comandos |
| --- | --- |
| Todos | `/help`, `/list`, `/msg jogador texto` |
| Anfitrião | `/give`, `/time`, `/tp`, `/heal`, `/spawn`, `/mode`, `/seed`, `/kick` |
| Anfitrião | `/allow jogador` e `/deny jogador`: libera os comandos acima a um convidado até ele sair, menos `/kick`, `/allow` e `/deny` (c) |

- TAB completa comandos, jogadores e itens. Seta para cima repete o último. Um erro diz como o comando se usa.
- No modo pontuação, comandos que ajudam a jogar são recusados (c).

## Testes

Escritos antes do código, sem tela:

- Os testes de referência sem alteração.
- Ligar, desligar e recarregar dezenas de vezes: listas, texturas e nomes voltam ao que eram, e a memória não cresce sem fim.
- Recarregar com mundo aberto, com blocos e criaturas de mods; com save que falha; com mod quebrado; com convidado.
- Cada tela do `Interface+`: mover, usar, soltar, fabricar, guardar, com teclado e toque, na largura do PC e na larga.
- Scripts hostis: tela sem saída, milhares de peças, laço infinito, item inexistente.
- Chat e comandos com dois jogadores: permissão, excesso de mensagens, texto malicioso.
- Editor ligado e desligado durante o jogo.

Sem teste nesta entrega: celular real, Wi-Fi real e controle físico.

## Fora desta entrega

Traduções dos textos de mods, barra rápida, arrastar itens com o mouse, janelas ImGui feitas por mods, chat fora da rede local, histórico salvo, editor no Android, geração de
mundo e regras (entrega 3).

## O que fica com quem constrói

Nomes internos, assinatura exata das funções, limites de peças por tela, ordem das tarefas e desenhos novos. `docs/modding.md`,
`docs/architecture.md`, `AGENTS.md` e `mods/dev/README.md` acompanham as mudanças.
