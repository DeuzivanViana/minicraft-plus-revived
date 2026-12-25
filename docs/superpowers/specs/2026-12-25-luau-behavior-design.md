# Comportamento em Luau: a luta de chefe (etapa 3 de 4)

Data: 2026-12-25. Estado: aprovado pelo Deuzivan e construído. A API completa está em
`docs/modding.md`. As escolhas marcadas com (c) são do Claude e podem mudar.

## Objetivo

Um mod deixa de ser só conteúdo parado. Ele ganha criaturas, chefes com fases e projéteis, itens que os invocam e armas com efeito. É o
primeiro passo real para um mod do porte do Calamity (Terraria). A medida de sucesso: instalar `mods/example`, invocar o Ruby King,
vencer as duas fases dele e receber a recompensa, sozinho ou em multiplayer, sem uma linha de C++ no mod.

## Decisões do Deuzivan

- A primeira entrega é uma luta de chefe completa. Eventos de mundo, como uma noite de invasão, ficam para uma entrega seguinte.
- Os dados ficam em JSON e as ações em Luau.
- O resultado precisa ser organizado, estável e modular.
- Quando estiver pronto e testado, vai direto para o `main`, sem PR.

## O que não pode acontecer

- O jogo original mudar, em mecânicas, textos, sorteios ou mundos. Os testes de referência continuam iguais.
- Um script fechar ou congelar o jogo, ler arquivos, usar a rede ou alcançar o código interno.
- Um mod parar de funcionar porque o código interno do jogo mudou.

## Abordagens consideradas

| Opção | Vantagem | Desvantagem |
| --- | --- | --- |
| **JSON para dados, Luau para ações** (escolha do Deuzivan) | Continua a etapa 2; os dados são conferidos antes de o mundo abrir; scripts curtos | Um chefe usa dois arquivos |
| Tudo em Luau | Um arquivo por chefe | Dois jeitos de fazer itens; erros nos dados só aparecem ao jogar |
| Ataques prontos no JSON | Dispensa programar | Chefes parecidos; cada ataque novo exige mudar o jogo |

## Arquivos de um mod

    mod.json             "api": 2
    items.json           ganha o campo opcional "script" em `material` e `tool`
    creatures.json       novo
    projectiles.json     novo
    scripts/<nome>.luau  novos
    textures/creature/<nome>.png     quatro quadros lado a lado: frente, costas, lado 1, lado 2
    textures/projectile/<nome>.png   8 x 8

A API passa para a versão 2. Mods da versão 1 funcionam sem mudança, e as novidades exigem `"api": 2` (c). Um jogo antigo recusa um mod da
versão 2 com a mensagem que já existe.

| Campo de criatura | Significado | Padrão |
| --- | --- | --- |
| `name`, `title` | como nos itens | |
| `health` | 1 a 1000000 | obrigatório |
| `size` | 16, 32 ou 48 pixels; o corpo que colide acompanha | 16 |
| `speed` | 0 a 4 | 1 |
| `touch damage` | dano a quem encosta; dobra no difícil, como nos monstros do jogo | 0 |
| `boss` | barra de vida, não some de longe nem de dia, um vivo por andar | false |
| `score` | pontos ao morrer | 50 |
| `drops` | lista de `item`, `min` e `max` | nada |
| `script` | arquivo em `scripts` | anda ao acaso |
| `spawn` | `levels` (sky, surface, caves, dungeon), `time` (day, night, any) e `chance` de 1 a 100; proibido em chefes | só por script |

Campos de projétil: `damage`, `lifetime` em ticks (até 1200) e `through walls`.

## Scripts

    scripts/ruby king.luau

    local attacks = require("attacks")   -- scripts/attacks.luau, do mesmo mod

    function tick(boss)
      local player = boss:nearestPlayer()
      if not player then return end
      boss:moveTowards(player)
      if boss.health < boss.maxHealth / 2 and boss:every(120) then
        attacks.ring(boss, "ruby shard", 12)
      end
    end

O jogo chama as funções que o script definir:

| De | Funções |
| --- | --- |
| Criatura | `spawned(self)`, `tick(self)`, `hurt(self, damage, by)`, `touched(self, player)`, `died(self)` |
| Item | `use(player, item)`: ao usar; devolver `true` gasta uma unidade ou um ponto de durabilidade |
| Item | `hit(player, target, damage)`: depois que uma ferramenta acerta uma criatura |

A API da versão 2, completa:

| Objeto | O que tem |
| --- | --- |
| Criatura e jogador | `x`, `y`, `health`, `maxHealth`, `name`, `level`, `isValid()`, `hurt(n)`, `heal(n)`, `distanceTo(alvo)` |
| Criatura de mod | `moveTowards(alvo)`, `moveAway(alvo)`, `stop()`, `teleport(x, y)`, `nearestPlayer()`, `every(ticks)`, `shoot(projétil, dx, dy)`, `shootAround(projétil, n)`, `remove()`, `data` |
| Jogador | `direction`, `shoot(projétil, dx, dy)`, `payStamina(n)`, `give(item, n)`, `notify(texto)` |
| `world` | `spawn(criatura, level, x, y)`, `isAlive(criatura, level)`, `creatures(level, x, y, raio)`, `time()`, `playSound(nome)`, `notifyAll(texto)`, `drop(item, level, x, y, n)` |

- `every(n)` conta a idade daquela criatura, então duas iguais não se misturam. `data` guarda números, textos e booleanos, e vai para o save.
- `nearestPlayer` ignora quem está no criativo, como fazem os monstros do jogo.
- Além disso há `math`, `string`, `table`, `print` (vai para o log com o nome do mod) e `require`, só para arquivos do próprio mod.
- Sons são os do jogo. Sons próprios ficam para depois.

## Partes no código

| Parte | Trabalho | Conhece |
| --- | --- | --- |
| `src/script` | Luau: criar o ambiente, carregar, chamar, limitar memória e tempo | só `runtime` |
| `src/minicraft/mod/script` | A API: liga o ambiente a criaturas, itens e mundo | `src/script` e o jogo |
| `ModCreature`, `ModProjectile`, `ScriptedItem`, `ScriptedTool` | O que existe no mundo | a API |
| `ContentMod` | Lê e confere os arquivos novos | as partes acima |

- O resto do jogo muda em poucos pontos: nome no save, leitura do save, sorteio de criaturas, barra do chefe, golpe com ferramenta.
  O teste de camadas passa a conferir que só `src/script` inclui arquivos do Luau.
- Um script nunca recebe um ponteiro, só o número (`eid`) da entidade, procurado de novo a cada uso. Assim uma criatura morta vira um objeto
  inválido em vez de memória perdida, e o coletor de lixo não precisa enxergar o Luau.
- Erros do jogo não atravessam o Luau: cada função da API os converte em erro do script.
- Luau 0.751, com SHA-256 conferido, só com compilador e máquina virtual. O gerador de código nativo fica de fora (c).

## Segurança e erros

| Limite | Valor (c) |
| --- | --- |
| Memória por mod | 32 MB |
| Tempo por mod | 250 ms no total de cada tick, e 1 s ao carregar |
| Por mod | 500 criaturas, 500 projéteis, 200 scripts de até 256 KB |
| Vivos no mundo, por mod | 200 criaturas criadas por script e 500 projéteis |
| `data` de uma criatura | 32 valores, 1 KB |

- Cada mod tem sua própria máquina virtual. Só entra código-fonte, nunca bytecode. Um `pcall` não consegue segurar o fim do tempo.
- Erro ao carregar: o mod inteiro fica desligado, com arquivo e linha na tela de mods, como na etapa 2.
- Erro durante o jogo: os scripts daquele mod param até o próximo início, o jogador é avisado e o log diz arquivo e linha. Itens, blocos e
  criaturas do mod continuam no mundo, sem ação, e nada é perdido no save (c). Uma criatura parada ainda pode ser morta.

## Mundo, saves e multiplayer

- **Sorteio:** as criaturas de mods têm uma passagem própria, depois da do jogo, com seu próprio gerador de números. Sem mods ela não roda,
  e com mods o sorteio do jogo não muda, exceto pelo limite de criaturas por andar, que é compartilhado.
- **Saves:** a linha é `mod/nome[x:y:vida:dados:andar]`, com `data` codificado para não usar separadores. Projéteis não são salvos, como os
  do jogo. Sem o mod, a linha é guardada como a etapa 1 já faz.
- **Dados danificados** em um save viram `data` vazio, e a vida é limitada ao máximo.
- **Multiplayer:** os scripts rodam só em quem hospeda e recebem o jogador que agiu. Convidados não precisam do mod.
- **Barra de vida:** a que o jogo já tem. Se houver um chefe do jogo no mesmo andar, a dele aparece primeiro.

## Mod de exemplo

`mods/example` ganha o Ruby King (3000 de vida, 32 pixels; persegue e, abaixo da metade, atira em círculo), o `ruby crown`, que o invoca à
noite na superfície, o `ruby shard`, um monstro comum que nasce nas cavernas e um efeito na `ruby sword`, que atira um estilhaço ao golpear.

## Testes

Escritos antes do código, sem tela: formato dos arquivos e mensagens de erro; luta inteira do exemplo; laço infinito, memória sem fim,
bytecode, `require` para fora do mod e `pcall` em volta do limite; criatura inválida usada por um script; salvar e abrir no meio da luta, com e
sem o mod; dois jogadores; e os testes de referência sem alteração. Compilar para Android confirma que o Luau funciona no NDK; o APK não é
entregue, porque o Deuzivan disse que não precisa dele por ora. Fica sem teste: um celular real.

## Fora desta entrega

Eventos de mundo, telas, geração de terreno, regras, biomas, sons e músicas próprios, efeitos de poção, `Spawner` de criaturas de mods, mudar
criaturas do jogo original, mods que usam outros mods e recarregar scripts sem reiniciar.

## O que fica com quem constrói

Nomes internos, divisão dos testes, formato da codificação de `data`, desenho das texturas do exemplo e a ordem das tarefas. `docs/modding.md`
recebe o guia completo da API e `docs/architecture.md` a nova camada.
