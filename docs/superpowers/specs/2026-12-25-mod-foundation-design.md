# Base para mods (etapa 1 de 4)

Data: 2026-12-25. Estado: direção escolhida pelo Deuzivan em 2026-12-25; ele pediu para seguir direto até o `main`.

## Objetivo

Organizar o código para que ele aceite mods sem mudar o jogo original, e dar às pessoas e aos modelos de LLM que mexem no projeto
as regras de que precisam. A medida do que os mods devem alcançar, no fim das quatro etapas, é um mod do porte do Calamity (Terraria).

## Decisões do Deuzivan

- Os mods podem mexer em quase tudo: conteúdo, comportamento, telas, geração do mundo e regras.
- O jogo original continua em C++. Os mods usam uma API própria, estável e com versão, feita em etapas.
- Um mod é instalado colocando a pasta dele na pasta de mods do jogo.
- Os mods precisam funcionar também no multiplayer, que ainda não existe.
- A etapa 1 vai direto para o `main`.

## Etapas

1. **Base** (este documento): registros, conteúdo de mods ausentes preservado, regras do repositório, guias.
2. **Conteúdo:** pasta `mods`, `mod.json`, itens, blocos e receitas em JSON, tela para ligar e desligar, botão de importar no Android.
3. **Comportamento:** scripts em Luau para mobs, itens, chefes e eventos, com limites de memória e tempo.
4. **Telas, geração do mundo e regras.**

## O que não muda na etapa 1

- Mecânicas, textos, sprites e mundos gerados. Os testes de referência não podem ser alterados.
- O formato dos saves de mundos sem mods, byte por byte.
- O que acontece com nomes desconhecidos que não são de mods: um bloco continua virando grama, como no jogo em Java.

## Nomes

O conteúdo de um mod se chama `mod/nome`, por exemplo `calamity/aerite ore`. São letras sem acento, números, espaço e `-`, com uma única
barra e até 100 caracteres. `_ , : ; [ ]` já separam campos nos saves, por isso são proibidos. Nenhum nome do jogo original tem barra.

## Conteúdo ausente

Quando um mundo tem conteúdo de um mod que não está instalado, o jogo o guarda e grava de volta igual:

| Conteúdo | No jogo | No save |
| --- | --- | --- |
| Bloco | textura de "ausente", sólido, não quebra nem explode | mesmo nome e mesmo dado |
| Item | textura de "ausente", não empilha, não faz nada | mesmo texto |
| Armadura vestida | vai para o inventário, e a barra de armadura zera | vira item |
| Criatura ou móvel | não aparece | mesma linha |

Um mundo pode ter no máximo 4096 blocos ausentes diferentes. Acima disso, ele é tratado como danificado.

## Registros

- `EntityRegistry` substitui a lista fixa de criaturas e móveis que `Load` usa. Uma entrada nova não exige mudar `Load`.
- `Items` e `Tiles` aceitam conteúdo novo e recusam nome repetido ou inválido. A busca de itens passa a usar um índice.
- As receitas e os biomas já ficam em listas que aceitam adições, e continuam como estão.
- `LegacyLoad` fica intocado: ele lê um formato antigo que não muda mais.

## Regras para o multiplayer

- Mods são identificados pelo nome, nunca pelo número de um bloco, que pode mudar de um computador para outro.
- A lógica dos mods roda no servidor. O cliente só desenha e envia ações.
- Servidor e cliente comparam a lista de mods e versões ao conectar.

## Repositório

- `AGENTS.md` com regras, comandos e armadilhas; `CLAUDE.md` que aponta para ele; `docs/architecture.md`; `docs/modding.md`.
- Um teste verifica as camadas: `runtime` não usa `platform` nem o jogo, `platform` não usa o jogo, e o jogo não menciona `mods/dev`.
- SDL e Boehm GC passam a ser conferidos por SHA-256 ao baixar.

## Abordagens consideradas

| Decisão | Opções | Escolha |
| --- | --- | --- |
| Abertura do jogo | API própria em etapas; jogo original como mod; acesso direto às classes | API própria (Deuzivan): não arrisca o jogo original e não quebra mods a cada mudança |
| Linguagem | Luau; Lua com LuaJIT; WebAssembly; C++ | JSON e Luau (proposta): feito para scripts de estranhos e fácil de aprender |
| Bloco ausente | salvar uma lista de nomes à parte; um bloco substituto por nome | substituto por nome: o save já guarda nomes, então o formato não muda |

## Pendências para as próximas etapas

- A tocha guarda no save o número do bloco que está embaixo dela. A etapa 2 precisa resolver isso antes de permitir tocha sobre bloco de mod.
- Efeitos de poção de mods precisam do mesmo cuidado que itens ausentes.
