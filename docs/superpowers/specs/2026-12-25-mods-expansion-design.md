# Interface com mouse e toque, celular e mais poder para os mods

Data: 2026-12-25. Pedido do Deuzivan depois de testar o `Interface+`, com a ordem de aplicar toda a lista do futuro. As escolhas marcadas com (c)
são do Claude e podem mudar.

## Objetivo

Mexer no inventário como num jogo de PC ou de celular, com botões de toque bem separados, e dar aos mods som, opções, dependências, ferramentas
de criação, mundo e regras. Tudo pela API dos mods, que passa a ser a **4**. Sem mods, o jogo continua igual.

## O que não pode acontecer

- Um item sumir ou se duplicar ao arrastar, também com lag, com o baú destruído no meio ou com o inventário mudando por baixo.
- Um mod deixar o jogador do celular sem o botão de pausa, ou com botões fora da tela.
- Tirar e vestir a armadura consertar a armadura.
- Mundos antigos mudarem, ou o mesmo mundo sem mods gerar outra terra.
- Um mod ler ou gravar arquivos fora do que o jogo lhe dá.

## Abordagens

| Opção | Vantagem | Desvantagem |
| --- | --- | --- |
| **Peças do jogo, dados em JSON e ações em Luau** (c, a mesma já aprovada) | O jogo cuida de toque, mouse, limites e multiplayer uma vez | Cada novidade precisa de uma peça |
| Dar aos scripts acesso direto ao mouse, à tela e aos arquivos | Mais livre | Cada mod refaz tudo, e fica inseguro |

## 1. Interface, mouse e toque

- **Arrastar.** Uma grade diz que seus itens podem ser arrastados, e lugares avulsos (mão, armadura) também recebem. O script só fica sabendo
  "saiu daqui, chegou ali", e a ação confere de novo nome e lugar. Soltar fora da janela derruba o item no chão. (c) Botão direito leva um só.
- **Mouse.** Passar por cima seleciona. **Toque:** numa grade que rola, arrastar rola, e segurar antes pega o item (c).
- **Equipar.** Mão e armadura têm lugar na aba do inventário. O jogo lembra o desgaste da armadura tirada, e ela volta igual.
- **Barra de atalhos.** (c) Os seis primeiros itens aparecem sobre o jogo, com as teclas 1 a 6, clique e toque. Arrastar no inventário escolhe a ordem.
- **Ordenar** por nome ou por tipo.
- **Convidados** têm o mesmo. O protocolo passa a ser 3.

## 2. Celular

Um mod pode trazer `touch.json`: onde fica o joystick e cada botão, o tamanho e a ação. O jogo confere limites e sobreposição, e sempre exige
andar, atacar, menu e pausa. `Interface+` põe um joystick à esquerda, o ataque grande no canto direito e os outros em arco, com espaço de um dedo
entre eles; inventário e criação ficam no alto, longe um do outro (c). Vale o mod ligado no próprio aparelho.

## 3. Chat

- Textos no meio exato das caixas, e caixas que não encostam umas nas outras.
- O histórico, as permissões de `/allow` e os silenciados ficam em `mods.json`, na pasta do mundo. Um mundo sem esse arquivo abre como antes.
- `/mute` e `/unmute` valem só para quem usa.

## 4. Tela de mods

Cada mod aparece com o ícone (`icon.png`, 16 x 16 ou 32 x 32), nome, versão e o começo da descrição; os detalhes mostram o texto inteiro, o autor
e as opções. A tela continua sendo do jogo, porque um mod não pode esconder o botão que o desliga.

## 5. Mods

- **Sons:** `sounds/<nome>.wav`, até 1 MB cada e 16 MB por mod.
- **Opções:** `options` no `mod.json`: ligar, número ou escolha. O script lê, só o jogador muda.
- **Dependências:** `needs` com versão mínima. Carregam antes, e seus itens e blocos podem ser usados. Um círculo é um erro.
- **Idiomas:** `lang/<código>.json`, e o jogo ganha português do Brasil.

## 6. Modo Desenvolvedor

Editor de texto com recarga na hora para as telas, e formulários que gravam itens e criaturas nos arquivos JSON do mod, com uma textura inicial.
Só grava em mods que são pastas.

## 7. Mundo e regras

- **Terra nova:** `features.json` espalha blocos (minérios, plantas) e `structures.json` põe construções pequenas, com nível, bioma e chance. O
  resultado só depende da semente do mundo, do mod e do lugar. O sorteio é separado do sorteio do jogo, então o resto da terra não muda.
- **Biomas:** `biomes.json` acrescenta tipos de terra da superfície em lugares sorteados do mesmo jeito.
- **Regras:** `rules.json` muda valores de uma lista fechada, com limites. Valem enquanto o mod está ligado.
- **Eventos:** `events.json` descreve invasões (quando, chance, ondas de criaturas, prêmio), e `world.luau` recebe avisos do mundo.
- Terra já gerada nunca muda.

## Entregas

1. Bugs, chat, mouse e toque, celular, tela de mods. 2. Sons, opções, dependências, idiomas e dados do mundo. 3. Mundo, regras e eventos.
4. Modo Desenvolvedor. Cada uma com testes e jogável sozinha.
