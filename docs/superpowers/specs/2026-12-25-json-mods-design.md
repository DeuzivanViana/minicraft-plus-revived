# Mods em JSON (etapa 2 de 4)

Data: 2026-12-25. Estado: o Deuzivan pediu para iniciar a etapa 2. As escolhas marcadas com (c) são do Claude e podem mudar na revisão do PR.

## Objetivo

Um jogador põe a pasta (ou o `.zip`) de um mod em `mods` e o jogo ganha itens, blocos e receitas novos. No Android, um botão importa o `.zip`.
Um mod danificado ou malicioso nunca fecha o jogo.

## Caminhos considerados

1. **Ler o `.zip` direto, sem extrair** (escolhido, c): não existe extração, então um arquivo não consegue escrever fora da pasta.
2. Extrair o `.zip` importado: permite editar no celular, mas abre a porta para caminhos maliciosos e sobras de versões antigas.
3. Ligar e desligar com o jogo aberto: mais cômodo, mas exige desfazer registros usados por mundos. Fica para depois; por ora vale no próximo início (c).

## Formato

    mods/calamity/ (ou calamity.zip)
      mod.json       { "api": 1, "id": "calamity", "name": "Calamity", "version": "1.0", "description": "..." }
      items.json     [ { "name": "aerite bar", "type": "material" }, ... ]
      tiles.json     [ { "name": "aerite ore", "tool": "pickaxe", "health": 40, "drops": [ ... ] }, ... ]
      recipes.json   [ { "station": "anvil", "makes": "aerite bar", "needs": { "Iron": 4 } }, ... ]
      textures/item/aerite bar.png   8 x 8
      textures/tile/aerite ore.png   16 x 16

O guia completo é `docs/modding.md`. Itens: `material`, `food`, `armor`, `tool`, `tile`.

## Regras

- Tudo é lido e conferido antes de registrar. Qualquer erro desliga só aquele mod, e a tela de mods diz o motivo.
- Campos desconhecidos são erro: um erro de digitação não passa despercebido (c).
- Uma receita só usa itens do jogo e do próprio mod (c). Receitas de mods ficam sempre liberadas (c).
- Os caminhos lidos são fixos ou montados com nomes já conferidos. Nada do mod vira caminho livre.
- Limites: 100 mods, 32 MB por zip, 1 MB por JSON, 2000 itens, 1000 blocos e 5000 receitas por mod.
- Quais mods estão desligados fica em `mods/disabled.json`, fora das preferências. Um mod novo começa ligado.

## Fora desta etapa

Blocos de mods não nascem no mundo (etapa 4), tochas e cercas não ficam em cima deles, e não há scripts (etapa 3).
