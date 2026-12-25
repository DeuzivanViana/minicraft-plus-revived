# Multiplayer local

Pedido do Deuzivan em 2026-12-25: adicionar o multiplayer local, seguro, estável e organizado, junto com a etapa 2 dos mods. Ele já deu o
sinal verde para construir, então as escolhas abaixo são minhas e ficam para ele revisar no PR.

## Objetivo

Até quatro pessoas na mesma rede (Wi-Fi ou cabo) jogam no mesmo mundo. O dono do mundo abre a partida pelo menu de pausa. Os outros digitam
o endereço e o código que aparecem na tela dele.

Fora desta etapa: jogar pela internet, procurar partidas automaticamente, tela dividida, chat e modo pontuação.

## Caminhos considerados

1. **Cada aparelho simula o mundo** e troca só os comandos. Usa pouca rede, mas o jogo original não é determinístico, e qualquer diferença
   separa os mundos para sempre.
2. **O anfitrião envia blocos, criaturas e inventários** e cada convidado desenha. É o caminho comum, mas exige um protocolo para cada bloco,
   criatura e menu, os mesmos mods em todos e muito código que lê dados vindos de fora.
3. **O anfitrião joga por todos e envia a imagem pronta** (escolhido). O convidado só envia botões, texto e toques. Não há como os mundos
   divergirem, todos os menus e mods funcionam sem código próprio, o convidado não precisa instalar os mods e o que chega de fora é mínimo.
   O preço é usar mais rede (perto de 1 MB/s por convidado) e mais processador do anfitrião.

## O que o jogador vê

- **Menu de pausa, "Abrir para a rede local":** mostra o endereço, o código e quem está jogando, e tem um botão para fechar a partida.
- **Tela de título, "Multiplayer":** nome, endereço, código e conectar. Nome e endereço ficam salvos; o código não.
- O mundo não para quando alguém abre um menu, nem quando o anfitrião abre o dele.
- Todos precisam dormir para a noite passar.
- Cada convidado tem inventário, vida e posição próprios, salvos dentro do mundo. Receitas liberadas e tutoriais são do mundo.
- As conquistas são do anfitrião, e só ele as ganha.
- Se a conexão cair, o convidado volta para o título com uma mensagem, e o personagem fica guardado para a volta.

## Segurança

- Toda a conversa é cifrada com TLS 1.3 (Mbed TLS), com chave combinada pelo código e troca efêmera. Quem não tem o código não entra,
  não lê e não altera nada. Quem descobrir o código depois não consegue ler o que foi gravado antes.
- O código tem 8 caracteres sorteados pelo gerador criptográfico e muda a cada partida. A chave sai dele por PBKDF2 com 200 mil voltas.
- Só endereços de rede local são aceitos, dos dois lados. Nada fica aberto fora de uma partida.
- Tudo o que chega tem limite: tamanho das mensagens, conexões em espera, tentativas, tempo de resposta, quantidade por tique. Uma mensagem
  errada encerra aquela conexão, nunca o jogo.
- O convidado só aciona uma lista fechada de ações. Pausar, salvar, atalhos de teste e a área de transferência do anfitrião ficam de fora.
- O nome do arquivo de um convidado é um resumo criptográfico do identificador dele, nunca um texto que ele enviou.

## Estabilidade

- A rede nunca bloqueia o jogo e não usa outra thread. Quando a rede não dá conta, quadros são pulados em vez de acumular.
- Um erro no tique de um convidado desconecta esse convidado, e o mundo continua.
- Jogando sozinho, nada muda: os testes de referência continuam iguais.

## Limites conhecidos

- O modo pontuação não abre para a rede, porque o fim de jogo dele encerra o mundo de todos.
- No Android, se o anfitrião sair do aplicativo, a partida para, e os convidados são desconectados.
- O app Android passa a pedir a permissão de internet, que o sistema concede sem perguntar.
