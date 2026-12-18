---
title: "NBMODES-IC8TEM — Manual do utilizador"
subtitle: "Versão 1.5.0 · dezembro de 2026"
lang: pt
toc-title: "Índice"
---

# O que é o NBMODES

O NBMODES-IC8TEM é um programa para os modos digitais de radioamador. É baseado no **WSJT-X 3.3.0-beta8** (K1JT e a equipa WSJT) e mantém todos os seus modos e descodificadores. Acrescenta funções retiradas do **JTDX** e do **MSHV** (LZ2HV) e outras escritas especialmente para VHF, meteor scatter, EME e DX em HF.

O programa foi pensado **também para PC antigos**: bastam Windows 7, 4 GB de RAM e 2 núcleos. Cada função pesada adapta-se à potência do PC, e o uso de RAM e CPU vê-se em **Ajuda › Recursos (RAM e CPU)…**.

Em resumo, em relação ao WSJT-X tem:

- uma janela principal redesenhada, com uma coluna de comandos à direita e disposições automáticas para ecrãs pequenos;
- a **fase tardia** FT8/FT4, que relê cada período com outros descodificadores e recupera os sinais mais fracos;
- o **Multi Answer** do MSHV (vários QSO ao mesmo tempo, mensagens compostas) e o **Hunt WP+**;
- os modos meteor scatter do MSHV (FSK441, JTMS, ISCAT, JT6M) e um **ecrã MS** para os pings;
- chat KST, DX cluster, aircraft scatter, janela EME, rotor, alertas de abertura tropo/Es;
- fontes SDR (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel) e **escuta de banda larga** em HF;
- o **filtro a priori**, que retém as descodificações AP duvidosas até serem confirmadas;
- atualizações silenciosas, um registo detalhado e um botão para comunicar problemas.

Este manual também se abre dentro do programa: **Ajuda › Manual do NBMODES…** mostra uma janela com índice clicável, pesquisa (Ctrl+F) e o botão **Abrir o PDF** para o imprimir.

> **Sobre os nomes.** Neste manual os comandos estão escritos como aparecem em português: *Menu › Submenu › Item*. Noutra língua os nomes mudam, mas a posição é a mesma.

# Novidades da 1.5.0

- **Vista MSHV** (*Ver › Disposição da janela principal › Vista MSHV*): uma só janela como no MSHV, com o ecrã MS lá dentro (período atual e anterior, Tom/Contraste, 2D/1D, D1/D2, Velocidade, Início e Banda, Guardar 1/Guardar 2, ZAP, NB2), Atividade da banda e Frequência Rx lado a lado. No mesmo menu volta-se à vista normal ou compacta.
- **Icom LAN**: novo rádio «Icom LAN» em *Definições › Rádio*: CAT, PTT e áudio a 48 kHz pelo cabo de rede, sem placa de som nem cabo USB; utilizador e palavra-passe no porta-chaves do sistema, modelo reconhecido automaticamente. *Ainda não testado com um rádio real.*
- **Uma só janela de Filtros**: o separador Filtros do WSJT-X passa a fazer parte da janela Filtros do NBMODES; as palavras-chave e os indicativos a ocultar estão num só campo.
- **Meteor scatter**: o «Gráfico rápido» é agora *Ver › Ecrã de meteor scatter*; o ecrã já não amplia o ping selecionado, tem um cursor «Nível da linha branca» (±20 dB) e já não tem o painel «Descodificações dos pings». Em MSK144/FSK441 o botão TX diz «TX 1st/odd» / «TX 2nd/even». A descodificação de um clique no ecrã corre à parte e já não bloqueia a janela.
- **MSK144**: cada ping vai logo para os descodificadores do WSJT-X e do MSHV e aparece logo na Atividade da banda; nos modos meteor scatter nenhum filtro retira linhas; «Automático» usa sempre os dois descodificadores.
- **Novo chat KST**: sala numa lista pendente, filtros por distância, «Para mim», «Só QRV neste modo», «Ocultar trabalhados»; mensagens numa tabela compacta e botões para indicativo DX, Sked?, QRV aqui, rotor, aircraft scatter.
- **Descodificações como no JTDX 2.2.160**: cores por omissão tiradas do JTDX; nas linhas CQ/73 o fundo vai até ao ponto; nas linhas coloridas o texto é preto em fundos claros e branco em fundos escuros, também depois de mudar de tema. Quando um período não mostra nenhuma linha, a sua linha cinzenta não fica: é substituída pela do período seguinte.
- **Menus**: «FT8 Activity» sem o dia; «Compensação AGC FT8» logo abaixo de «Reduzir descodificações falsas»; os dois benchmarks em *Ferramentas › Testes e comparações*; nomes dos temas traduzidos.
- **Registo detalhado**: o ficheiro guarda só o último dia, o resto vai para o arquivo (*Ficheiro › Registo detalhado*).
- **EME e banco de ensaio**: Doppler comparado com o MSHV-IC8TEM e com um cálculo independente (o NBMODES está certo até 10 GHz); Q65-60D e Echo testados com sinais simulados; comparação LDPC(128,90) versus LDPC(174,91) em `docs/LDPC-128-90-vs-174-91.md`.
- **Linux**: resta apenas o pacote x86_64.

# Novidades da 1.4.1 e da 1.4.2

- **Descodificações ao estilo do JTDX**: o DT positivo e o negativo estão na mesma coluna; o carácter com o ponto LoTW vem logo a seguir à linha cinzenta do período; depois o país e a marca a priori (a1…a9, (L)). Uma novidade (DXCC, quadrado, prefixo, indicativo) colore o fundo de toda a linha, a negrito.
- **Vista compacta**: frequência, relógio e «TX 00/30» só na faixa de cima; os seis botões grandes numa grelha 2×3; Tx1–Tx6 estreitos com Vol RX, AGC, Vol TX e nível em coluna à sua direita; um botão **Filtros** ao lado de «TX 00/30» (clique = filtros ligados/desligados, verde = ligados; clique direito = janela dos filtros).
- **Vista normal**: quando não há espaço ao lado dos botões grandes, os volumes vão em coluna à direita de Tx1–Tx6. Botões grandes mais pequenos (10 pt) e margens laterais mais estreitas.
- **Tema «Malva»** em *Ver › Tema*.
- **FT8 como no JTDX 2.2.160**: compensação do AGC (*Descodificar › Compensação AGC FT8*, desligada por omissão: ligue-a só com o AGC do rádio ligado) e DT center automático.
- **Multi Answer**: com mais RR73 do que slots, só são registados os QSO cujo RR73 vai realmente para o ar.
- **CALL3.TXT**: um só ficheiro com 1.324.009 indicativos (fontes descarregadas, locators fixos dos logs do IC8TEM, vhf.csv, call3 do JTDX) e o cluster **DM4X**, que corrige os locators declarados pelas estações.
- **FT8 Activity**: dia e hora em UTC, extrato ADIF para enviar no fim da noite ou ao fechar, locator a partir da comparação de várias fontes (ver o capítulo FT8 Activity).
- **Escuta de banda larga**: o campo Frequências aceita também «7.074.000», «14074 kHz», «28.074FT4» e diz o que não percebeu.
- **EME**: Tx Shift até ±999,999 MHz em passos de 1 kHz, com a frequência de TX real.
- **Linux**: pacotes para Arch Linux ARM (aarch64) e Arch/Manjaro/EndeavourOS (x86_64), instalador (`sudo pacman -U …`) ou arquivo para usar sem instalar (`./nbmodes.sh`).

# Instalação e primeiro arranque

## Instalar

1. Execute o instalador `NBMODES-IC8TEM-…-win64.exe` e siga os passos. O NBMODES instala-se ao lado do WSJT-X e do JTDX sem lhes tocar: pastas, definições e logs ficam separados.
2. O instalador não contém a API do SDRplay nem a DLL da Icom para ExtIO: se precisar delas, descarregue-as dos sites dos fabricantes.
3. No primeiro arranque corre o **teste de aceitação automático**: verifica áudio, CAT, o descodificador com ficheiros WAV de teste, pastas e rede, e escreve o resultado no registo detalhado (linhas `COLLAUDO`). Nunca transmite.

## Primeiro arranque guiado

No primeiro arranque uma janela propõe, passo a passo:

- **importar as definições** do WSJT-X, JTDX ou MSHV (**Ficheiro › Importar definições do WSJT-X / JTDX / MSHV…**). Os ficheiros dos outros programas são só lidos: vê uma pré-visualização e as definições aplicam-se quando carrega em OK;
- **importar o log** do QLog, Log4OM, CQRLOG ou de um ficheiro ADIF (**Ficheiro › Log › Importar QSOs**). O log original nunca é alterado;
- verificar **indicativo, locator e placa de som**. Se faltar a placa de som, um aviso di-lo logo.

Para refazer tudo desde o início use **Ficheiro › Reconfiguração guiada…**, que percorre os mesmos passos.

## Perfis de estação

Se usa vários rádios ou estações, cada configuração do WSJT-X é um **perfil**. O menu **Perfis** da barra de menus lista-os: o ativo está assinalado e os outros ativam-se com um clique (rádio, áudio e todas as definições do perfil mudam juntos).

# A janela principal

## As zonas da janela

- **Atividade da banda** (à esquerda): todas as descodificações do período.
- **Frequência Rx**: as linhas da sua frequência de receção e do QSO em curso.
- **Cartão de comandos**: mensagens Tx1–Tx6, frequência, relógio, botões grandes (Ligar Tx, Parar Tx, Monitorizar, Sintonizar), volumes RX e TX.
- **Coluna da direita**: os cartões recolhíveis **Estado**, **Filas e listas**, **Descodificar**, FT8 Activity e Filtros. Arraste a faixa da margem para a alargar ou estreitar; duplo clique para voltar à largura automática.
- **Botões de modos e bandas**: em cima ou à direita em coluna (**Ver › Bandas e modos à direita**). Com **Ver › Botões de modo e banda…** escolhe que botões mostrar.

## Disposição automática e ecrãs pequenos

**Ver › Disposição da janela principal** oferece três opções:

- **Automática**: o NBMODES escolhe a disposição segundo a largura e a altura da janela;
- **Atividade da banda em toda a altura**: descodificações à esquerda em toda a altura, comandos à direita;
- **Clássica**: a disposição do WSJT-X.

Se a disposição escolhida não couber na janela, o NBMODES usa a mais próxima que cabe e escreve-o no registo (linha «Disposizione finestra»).

### Vista compacta (dois NBMODES lado a lado)

**Ver › Vista compacta** (Ctrl+Shift+P) serve para ter dois NBMODES um ao lado do outro num ecrã de 1920×1080, por exemplo um por rádio. Em vez da barra de menus e dos botões há uma só linha:

- **☰** abre todos os menus (também com Ctrl+Shift+M);
- o **nome da instância** (o dado com `-r`, por exemplo `nbmodes.exe -r "IC-9700"`) na sua cor; a cor é também a margem superior da linha e muda-se com **Ver › Cor da instância…**;
- as listas pendentes **Banda** e **Modo**, depois frequência, hora UTC, período TX, nível de áudio e estado do CAT.

A Atividade da banda ocupa toda a altura à esquerda; à direita ficam Frequência Rx, o cartão de comandos e por baixo **Multi Answer** (desligado: um cartão pequeno com **Ligar**). Os cartões Estado, Filas e listas e Descodificar, a legenda e os botões desaparecem. Em WSPR a coluna dos cartões fica. Carregue de novo em Ctrl+Shift+P para voltar à janela completa.

Em ecrãs menores que 1600×900, **Definições › Geral › Ecrã** tem o item **Ecrã pequeno**: botões e campos mais finos e o tipo de letra MS Shell Dlg 2 a 8 pontos. Com **Automática** decide o programa no arranque.

## Cartão Estado

O cartão **Estado** mostra numa grelha: rádio e CAT, TX, potência e ROE, atividade em curso, última transmissão, Doppler, rede, áudio, uso de RAM e CPU. Se o rádio não responder, se o áudio faltar mais de 10 segundos ou se o CAT perder respostas, o aviso aparece aqui e não numa janela pop-up.

## Relógio e período

- O grande **relógio UTC** mostra também a diferença em relação ao servidor NTP (por omissão `pool.ntp.org`, muda-se com o botão direito). Acima de ±0,5 s fica vermelho.
- A **barra do período** é verde no seu período, cinzenta em receção e vermelha em transmissão.
- A caixa **TX 15/45** (ou 00/30) diz em que metade do minuto transmite.

## Frequência: cliques e roda

Sobre a frequência (QRG) pode:

- **clicar com o botão esquerdo num algarismo** para o baixar e **com o direito** para o subir, como no JTDX;
- usar a **roda** do rato sem clicar: sobre um algarismo muda esse algarismo, noutro sítio move ±1 kHz. A frequência vai para o rádio 150 ms depois do último passo. Em transmissão a roda não faz nada.

# Definições

Abra-as com **Ficheiro › Definições...** ou **F2**. Se as abrir em receção, a abertura espera pelo fim do período: não perde descodificações. Em ecrãs pequenos a janela fica dentro do ecrã e cada página desliza.

> **A roda sobre os campos.** Uma caixa numérica ou uma lista pendente muda de valor com a roda **só depois de um clique no campo**. Sem clique, a roda desliza a página: nada muda por engano.

## Rádio (CAT)

- Escolha rádio, porta e velocidade como no WSJT-X. Para os rádios SDR há o **TCI** (ExpertSDR, SunSDR e compatíveis), com áudio RX e TX por TCI sem reiniciar.
- **Pesquisa do CAT**: se não souber que definições usar, a pesquisa automática experimenta porta, velocidade, controlo de fluxo e RTS. Nunca transmite. Também arranca da janela de erro do rádio.
- **Split**: «Rádio» ou «Simular» (Fake It). Se o ExpertSDR voltar a ligar o split sozinho, o NBMODES desliga-o de novo.
- **Desvios dos transverters**: em **Definições › Frequências**, para cada banda, com desvios RX e TX separados (coluna *Offset TX*; vazia = como RX).
- Se uma banda for **recusada pelo rádio** (por exemplo 144 MHz num equipamento só HF), aparece logo um aviso e a frequência continua editável.
- **Erros isolados do CI-V** (IC-7300 e semelhantes): o Hamlib tenta três vezes antes de fechar o controlo. Conselho: *CI-V Transceive* desligado e nenhum outro programa na mesma porta CI-V.

### Vários programas no mesmo rádio

O NBMODES oferece um **servidor rigctld** (127.0.0.1:4532) e um **servidor TCI** (ws://127.0.0.1:41001) para outros programas: **Ferramentas › Servidores para outros programas**. É melhor do que um repartidor de portas: se o NBMODES vir na sua porta CAT respostas destinadas a outro programa, indica-o no cartão Estado («CAT: faltam respostas»).

## Áudio

Como no WSJT-X. Além disso, o cartão Estado tem um indicador do nível de entrada e avisa se o áudio faltar. Os volumes **Vol RX** e **Vol TX** estão na fila dos botões grandes; o valor em dB pode escrever-se à mão.

## Geral: sequência automática

- **Watchdog de TX**: minutos de transmissão sem intervenção após os quais a TX para. O mesmo valor está também na janela principal.
- **Repetições sem resposta** e **depois CQ**: após quantas transmissões da mesma mensagem sem resposta a sequência automática desiste (4 por omissão, 0 = nunca). Com *depois CQ* desligado (por omissão) a transmissão para (Ligar Tx desligado, o indicativo DX fica); com *depois CQ* ligado o DX é apagado e o programa volta ao CQ. Vale com *Auto Seq* ligado, não com Multi Answer, Fox/Hound e concursos.
- **MS: desistir após**: nos QSO aleatórios em meteor scatter (MSK144, FSK441, JTMS, ISCAT, JT6M), com Auto ligado, após quantos minutos sem um ping da estação chamada o programa volta ao CQ (10 por omissão, 0 = nunca).
- **Filtragem do log** (sob os dados da estação): «Usar o indicativo atual» e «Filtrar o log a partir da data/hora». Garantem que só os QSO certos contam como «já trabalhados».

## Log e LoTW

Utilizadores LoTW: um indicativo conta como utilizador LoTW se enviou há menos de N dias **ou** depois de uma data escolhida. A marca LoTW no fim da linha liga-se em **Ver › Aparência**.

# Descodificação

## FT8 e FT4 em três tempos

O NBMODES descodifica cada período FT8 em três momentos:

1. **descodificações antecipadas** por volta de 11,8 e 13,5 s, para ver logo os sinais fortes;
2. **descodificação final** por volta de 14,7 s, a que guia a sequência automática;
3. **fase tardia** (*Descodificar › Fase tardia FT8/FT4 (3.ª descodificação: beta8, MSHV, Decodium)*): durante o período seguinte, num processo separado, o mesmo áudio é relido pelo descodificador beta8, pelo MSHV e pelo Decodium. As linhas encontradas assim têm **(L)** na coluna das anotações e passam por um filtro contra falsas descodificações (formato, ALLCALL7/CALL3, indicativos ouvidos na última hora).

A fase tardia é **automática**: desliga-se se a descodificação final chegar atrasada ou o PC estiver no limite, e volta a ligar-se quando tudo regressa a tempo. As linhas `FASE TARDIVA` do registo dizem o que fez. Nos testes deu cerca de 4 % mais linhas em FT8.

As linhas tardias clicam-se como as outras. Se uma linha tardia for uma resposta para si e chegar **dentro de 3 segundos** do início do período (1,8 s em FT4), o Multi Answer responde logo neste período.

> No Windows 7 o Decodium não arranca (precisa de Qt6): a fase tardia continua com beta8 e MSHV.

## PC lentos: redução de candidatos

Se a descodificação não acompanhar, o NBMODES alivia-a por degraus (**Descodificar › Potência do PC**):

1. primeiro reduz os candidatos FT8 a 60 %, 40 % e 25 %, sem perder linhas;
2. depois baixa sensibilidade e ciclos, só se ainda for preciso.

Com **Redução de candidatos (FT8): Automática** faz tudo sozinho; também a pode fixar ou desligar. As linhas `NBM decode load level` do registo dizem em que degrau está.

## Deriva (a partir de 144 MHz)

Em VHF e acima, quando o DX (ou um sinal perto da sua frequência RX) não é descodificado, o NBMODES procura uma **deriva linear** até ±5 Hz/s (ajustável de ±2 a ±6 no separador Descodificar), corrige-a e tenta de novo. As linhas recuperadas assim terminam em **d**. Método MadModem de IZ6NNH.

## Descodificações a priori (AP) e filtro a priori

As descodificações a priori (marcadas a1…a9, q1…q3) são as mais fracas mas também as mais sujeitas a erro. O **filtro a priori** (**Ver › Benchmark a priori**):

- retém as descodificações AP mais fracas do que o limiar (por omissão −22 dB) e escreve-as só no ALL.TXT;
- mostra-as com a marca **[PSK]** quando o emissor está ativo no PSK Reporter nos últimos 5 minutos, ou **[BIS]** quando a mesma mensagem volta num período posterior;
- **mostra sempre logo** as mensagens para si da estação com quem está em QSO.

A partir de 50 MHz o filtro está desligado por omissão (caixa «Também a partir de 50 MHz»). A janela do benchmark mostra estatísticas e permite mostrar à mão as linhas retidas (marca **[MAN]**, nunca passada à sequência automática) ou confiar num emissor durante a sessão.

## Ruído e interferências

- **NB2** (FT8, «com e sem»): uma passagem com o noise blanker e outra sem.
- **AGC −60 dB**: se o rádio não permitir mudar o AGC por CAT, há uma atenuação RX por software ajustável por banda.

# Cores, notificações e filtros

## Cores das linhas

As cores seguem o JTDX: **a cor aplica-se sempre à linha inteira**.

- O **texto** diz o tipo de mensagem: CQ a preto, mensagens para si a vermelho e negrito, linhas do seu DX com outros a cinzento.
- O **fundo** diz o que é novo: DXCC, quadrado, prefixo, indicativo, também «na banda» ou «no grupo de bandas».
- **Já trabalhados**: riscados.
- As cores só se usam nas linhas a trabalhar (CQ, 73, quem o chama), para evitar um efeito «arlequim».

A ordem de prioridade e as cores mudam-se em **Definições › Cores**, para todas as bandas ou por grupos (HF, VHF, UHF, Up).

### Tema escuro: linhas cinzentas e linhas a negrito

Nos temas escuros o texto normal é quase branco, por isso o cinzento e o negrito notam-se mais do que no tema claro. Não são defeitos: dizem o que é a linha.

- **Cinzento** (cor «outras mensagens padrão», #9eb3a9 por omissão no tema escuro, altera-se em Definições › Notificações):
  - **o teu DX** (o indicativo no campo DX) está em QSO com outra estação: as linhas dele ficam cinzentas, vês que está ocupado e que não são para clicar;
  - com **«colorir cada linha»** ativo, todas as linhas de QSO entre outros (relatórios, R-xx, RR73) que não são CQ ou 73;
  - as **descodificações incertas** (a priori com «?»), na cor «incerto».
- **Negrito**:
  - as mensagens **para ti** (o teu indicativo primeiro), na cor «o meu indicativo» (verde claro no tema escuro, vermelho escuro no claro), como no JTDX;
  - as linhas que trazem uma **novidade** (DXCC, quadrícula, prefixo ou indicativo novos): toda a linha fica com o fundo da cor da novidade.

As linhas CQ e 73 têm a cor de texto «CQ» (quase branco no tema escuro, preto no claro) e o fundo da novidade, se houver.


## Trabalhado por grupo de bandas

No cartão Filtros, **«Trabalhado = todo o grupo de bandas»**: um indicativo trabalhado numa banda do grupo (HF 1,8–28 MHz, ou a partir de 50 MHz) conta como trabalhado em todas. A partir de 50 MHz um DXCC ou quadrado novo na banda continua por trabalhar.

## Notificações

**Definições › Notificações** tem os quatro itens do JTDX: outras mensagens padrão, RR73/73, texto e fundo invertidos, e as **marcas** (vermelho/azul, ocultar o carácter AP). Os **alertas sonoros** estão desligados por opção.

## Filtros

- **Ferramentas › Filtros: DXCC, quadrados, continentes…**: continentes como botões, DXCC e quadrados a mostrar ou ocultar, «só novos», e o botão **ocultar o meu continente** (retirado do seu indicativo, como no JTDX). As linhas filtradas ficam no ALL.TXT; **as linhas para si passam sempre**.
- **Filtros de mensagens** (como no JTDX): ocultar texto livre, mensagens de concurso e de telemetria.
- **Só estações LoTW** e **Ocultar estações que não usam LoTW**.
- **Filtros UDP**: só os CQ e as mensagens para si vão para o JTAlert, GridTracker e semelhantes, nunca as descodificações incertas.

# Fazer um QSO

## Duplo clique e primeira mensagem

Um **duplo clique** numa descodificação prepara o QSO. Pode escolher começar com **Tx1** (indicativos e locator) ou diretamente com o **relatório** (Tx2). Com um **clique direito** numa linha escolhe «Chamar com o locator (Tx1)» ou «Chamar com o relatório (Tx2)» só para esse QSO.

Com indicativos compostos ou não padrão o Tx1 é obrigatório. Em Fox/Hound decide o duplo clique; com o Multi Answer ligado, o duplo clique põe a estação na fila.

## Sequência automática

- Funciona como no WSJT-X, mais a regra do JTDX: se a estação chamada não responder e responder uma estação chamada nos últimos 2 minutos, a sequência automática **segue-a** (linhas `W2` no registo). Não vale sob o Multi Answer por slots.
- A TX não arranca se for tarde demais: em FT8 dentro de 4,5 s do início do período, em FT4 dentro de 1,8 s. Para lá disso a mensagem truncada já não poderia ser descodificada.
- O QSO é registado como no WSJT-X. Com o Multi Answer o mesmo indicativo não é registado duas vezes em 10 minutos.

## Procurados e DXpeditions

**Acessórios › FT8/FT4 › Listas Procurados (WP) e DXpedition…**: indicativos, prefixos (com `*`), entidades DXCC e locators. As linhas correspondentes tomam a sua cor. Quando regista um QSO com uma estação procurada, ela sai sozinha da lista.

# Multi Answer

O **Multi Answer** (do MSHV de LZ2HV) responde a várias estações: uma após outra, ou juntas em **slots simultâneos** como o Fox do WSJT-X. Ligue-o com **Acessórios › FT8/FT4 › Multi Answer**; as opções estão em **Opções do Multi Answer…**.

## A fila

As estações que o chamam entram numa fila, ordenada assim:

1. as estações com **«Responder agora»** (clique direito numa linha);
2. as estações **a meio do QSO** (já lhe enviaram R+relatório ou RRR);
3. depois conforme a sua escolha: novidades (DXCC, quadrado), a mais distante, a mais forte ou a ordem de chegada.

As estações já trabalhadas são saltadas. Duplo clique numa linha = pô-la na fila; Ctrl+clique = retirá-la. Se clicar numa estação que não o chamava, o QSO começa no Tx1.

## Slots simultâneos e mensagens compostas

- Com vários slots, os sinais somam-se a 60 Hz de distância, como o Fox. Duas estações recebem resposta juntas com a mensagem composta **SMSG** («C1 RR73; C2 <EU> relatório»), só com indicativos padrão.
- Os indicativos compostos ou não padrão são enviados entre **< >** como faz o WSJT-X.
- Com menos QSO do que slots, um **slot livre chama CQ** (como no MSHV).
- As marcas dos slots e da fila veem-se no espectro.

## Limites e desbloqueio

Sem desbloqueio, vários slots só são permitidos em HF a mais de 4 kHz das frequências padrão. Em VHF (≥ 50 MHz), perto das frequências padrão e com FT8 Activity há **1 slot**. A caixa **Desbloquear** (como no MSHV-IC8TEM) retira estes limites: use-a com critério.

## Fase tardia e Multi Answer

- Uma chamada encontrada pela fase tardia dentro de 3 s, com a fila vazia, recebe resposta logo no mesmo período.
- As descodificações lentas de períodos passados **vão sempre para a fila** para o período seguinte.
- O Multi Answer só para com Parar Tx, o watchdog ou um erro. Cada escolha está no registo (linhas `MULTI ANSWER`).

# Hunt WP+

O **Hunt WP+** (dos derivados do WSJT-Z) procura estações interessantes e chama-as sozinho. Ligue-o com o botão **Hunt WP+** do cartão QSO; o botão ⚙ abre as opções.

- **Fila prioritária**: Ctrl+duplo clique numa linha (▶ n no fim da linha).
- **Escolha da seguinte**: DXCC, quadrado ou banda novos, com SNR, LoTW, continente («fora do meu continente») ou «a mais distante»; primeiro as que o ouvem no PSK Reporter (📶).
- **Pounce**: até 8 chamadas a uma estação, depois passa à seguinte; nunca duas vezes a mesma estação na banda.
- **Auto CQ**, **Auto Answer** (quem responde ao seu CQ vem logo depois da fila), alternância, limite de QSO, escuta sem TX, RR73 rápido, paragem por inatividade.

O Hunt e o Multi Answer **não funcionam juntos**: ligar um desliga o outro. O FT8 Activity também desliga o Hunt. Cada escolha está no registo (linhas `CACCIA`).

# FT8 Activity de quarta-feira

Para a noite do **ft8activity.it**: **Acessórios › FT8/FT4 › Wednesday FT8 Activity**.

- Ao ligá-lo, escolha a **hora de início da noite**: os QSO anteriores não contam como já trabalhados. O log não é alterado.
- Um só slot, sem SMSG. O quadro conta QSO, multiplicadores (quadrados de 4 caracteres) e pontuação.
- Ao ligá-lo o NBMODES verifica o **CALL3.TXT** e lança todas as atualizações (LoTW, CALL3, locators em falta do G7VRD) com um resumo.
- **Dia e hora** (*Opções do FT8 Activity…*): recomenda-se sempre **quarta-feira 17:00–21:00 UTC**, que é também o valor por omissão; podem escolher-se outros dias e horas, sempre em UTC. Se estiver ligado no arranque mas hoje não for o dia escolhido, fica desligado nesse dia e volta sozinho na vez seguinte.
- **Extrato ADIF para enviar**: à hora de fim aparece o resumo da noite com a pergunta «Queres o extrato ADIF do registo para enviar?»; a mesma pergunta é uma caixa de verificação na janela de fecho do programa. Respondendo que sim, escolhe onde o guardar (`FT8Activity_<date>_<call>.adi`) e o ficheiro abre-se. Com «Parar o FT8 Activity sozinho à hora de fim» também o quadro para.
- **Locator do QSO**: com a atividade ligada, o locator registado resulta da comparação das fontes, por esta ordem: descodificações, chat ON4KST (se estiver ligado), PSK Reporter, cluster DM4X. Uma fonte inferior só pode refinar o locator de 6 caracteres dentro do mesmo quadrado. A comparação está no registo detalhado (linhas «FT8 Activity, locatore»).

# Meteor scatter

## MSK144

- **Período T/R por banda**: 30 s em 2 m, 15 s em 6 e 4 m (ajustável). As mensagens curtas **Sh** estão desligadas por omissão. O **F Tol** está no máximo por omissão (500 Hz).
- **Todos os pings**: cada ping com o seu próprio SNR, como no MSHV.
- **Descodificadores MSK144** (*Descodificar › Descodificadores MSK144*): **Automático** (por omissão) usa o WSJT-X e o MSHV juntos nos PC rápidos e só o MSHV nos lentos (2 núcleos ou menos, ou o descodificador do WSJT-X acima de 35 % do tempo: linha «Decoder MSK144» no registo); também pode escolher WSJT-X + MSHV, só WSJT-X ou só MSHV. Com os dois, as linhas são marcadas **(W)**, **(M)** ou **(WM)** se ambos as encontrarem. Os dB do MSHV são convertidos para a escala do WSJT-X.
- **Ficheiros WAV**: com «Gravar descodificados», um WAV curto por cada ping descodificado (0,5 s antes e 1,5 s depois), não o período inteiro.
- **ZAP e NB2**: retiram as portadoras fixas e os impulsos curtos sem tocar nos pings.
- Nos modos MS o **AGC tem de estar desligado**: o NBMODES pede-o com uma janela e desliga-o por CAT quando pode.

## Ecrã MS

Nos modos meteor scatter abre-se o **ecrã MS** (em vez do Gráfico rápido do WSJT-X):

- ampliação do ping e período inteiro com cascata e curva de potência;
- linhas vermelhas nas descodificações e **lista de todos os pings do período**, também os não descodificados (linha cinzenta com «—»): **duplo clique** num ping não descodificado = descodificá-lo, clique direito = janela estreita ou dupla;
- por baixo da lista a **estatística da sessão**: períodos com pings, pings encontrados e descodificados (%), linhas, duração média e máxima, melhor sinal;
- **clique esquerdo** num ping = descodificação estreita, **clique direito** = descodificação mais larga, sempre na profundidade máxima;
- caixa **Auto (rede neuronal)**: uma pequena rede reconhece meteoros, aviões, faíscas e portadoras e escolhe sozinha as zonas a descodificar de novo, com uma fração do CPU.

## FSK441, JTMS, ISCAT, JT6M, FSK315 e MSKMS

Estes modos usam os **descodificadores e geradores do MSHV** dentro do NBMODES, em receção e em transmissão. O modo escolhe-se no ecrã MS. As linhas vão para a Atividade da banda e para o ALL.TXT com o nome do modo. O descodificador do MSHV já mostra todos os pings.

## Pontos quentes

Nas linhas dos modos MS aparecem os **ângulos dos pontos quentes** A e B (azimute direto ± δ, tabela AMS), como no MSHV.

# EME

- **Q65 Pile-up** (*Descodificar › Q65 Pile-up (DXpedition EME)*): lista de quem chama no cartão Q65, clique = chamar, # = copiou-o, FTOL múltiplo.
- **Janela EME…** (*Acessórios › EME*): tabela de spots VHF+ com azimute e elevação da Lua para si e para o DX, Dgrd e a marca ✓ quando a Lua é visível para ambos. Duplo clique = indicativo DX.
- **Abrir o chat EME (emechat.com)**: abre-se no navegador externo (Edge). Se o Edge ou o WebView2 derem problemas, use **Reparar Edge / WebView2…**.
- **Temperaturas de ruído EME…**: a temperatura de ruído do recetor por banda, usada no cálculo do Dgrd.

# VHF: tropo, aviões, chat e rotor

## Aircraft scatter

**Acessórios › Aircraft scatter**: a partir de 144 MHz, com o locator do DX, o NBMODES lê as posições dos aviões (airplanes.live, OpenSky como reserva) e avisa quando um avião atravessa o volume comum. A janela mostra avião, altitude (FL e metros), início e duração da janela e o Doppler. As opções excluem os aviões abaixo do seu horizonte e os de ângulo de chegada alto demais; pode enviar as janelas ao DX por KST.

## Chat KST

**Acessórios › Chat & Cluster › Chat KST…**: cliente ON4KST em três painéis (mensagens, estações, escrita), com distância e azimute de cada estação, um ponto de avião (roxo = agora, vermelho = dentro de 3 minutos) e um quadrado verde se a estação estiver confirmada no PSK Reporter. A palavra-passe fica só no cofre de credenciais do Windows. Em 160/80 m usa a sala Low Band.

## DX cluster

**Acessórios › Chat & Cluster › DX cluster…**: janela com filtros de banda e modo; clique = QSY e indicativo DX, duplo clique = chamar. A partir do clique direito numa descodificação pode enviar um spot ao cluster ou ao DXSummit (sempre com confirmação).

**Cluster DM4X** (dm4x.ddns.net:8500, spots do PSK Reporter): liga-se sozinho quando o sublinhado do PSK Reporter está ligado, com o seu indicativo e «-7». Quem lhe faz um spot fica logo sublinhado a amarelo, durante 30 minutos; o locator de 6 caracteres declarado por quem faz o spot corrige o CALL3.TXT. A ligação é aguardada até 60 s, e as novas tentativas fazem-se a partir de 60 s.

## Quem me ouve e alerta tropo/Es

- **Acessórios › Janelas › Quem me ouve (PSK Reporter)…**: país, estações, distância, SNR e azimute da última meia hora.
- **Alerta tropo/Es**: se as suas descodificações mostrarem distâncias acima de 800 km em 2 m ou acima de 1500 km em 6 m, o NBMODES avisa com a direção e as estações. Usa só as suas descodificações, sem rede.

## Rotor

**Ferramentas › Rotor (rotctld)…**: com o servidor rotctld do Hamlib, um duplo clique numa descodificação roda a antena para o DX; um aviso indica quando o DX está fora do lóbulo. Para o aircraft scatter há também o PstRotator por UDP (porta 12040).

# Satélites e crossband

**Ferramentas › Crossband RX/TX (satélites, split)...** serve para receber e transmitir em bandas diferentes:

- **QO-100** (FT8/FT4, não inversor);
- **RS-44** (inversor: a subida vai em LSB);
- **160 m Ásia** (split 1840/1908 kHz);
- um **par personalizado**.

Como funciona:

1. É preciso **Operação Split «Rádio» ou «Simular»**: RX e TX vão para o rádio em separado.
2. Os osciladores de transverters, conversores ou LNB vão em **Definições › Frequências**: desvio RX na banda de descida, desvio TX na banda de subida.
3. O par só está ativo quando o mostrador RX está perto da sua frequência. Sob a frequência aparece «⇄ TX … MHz» (laranja se a TX fosse recusada).
4. **A transmissão nunca é automática** e é recusada se o rádio não estiver na frequência TX calculada ou a subida estiver fora do transponder.
5. O QSO é registado como o LoTW o quer: subida em FREQ/BAND, descida em FREQ_RX/BAND_RX, PROP_MODE SAT e SAT_NAME.

A **correção RX** compensa a deriva do LNB do QO-100: ajuste-a até o farol cair onde deve.

# SDR e escuta de banda larga

## Fontes SDR

**Ficheiro › Fonte SDR de receção…** liga um SDR em vez (ou ao lado) do áudio do rádio:

- **SDRplay** (RSP1 e família) com a API do SDRplay instalada à parte;
- **TCI I/Q** (ExpertSDR, SunSDR);
- **ExtIO** para HDSDR, incluindo a saída I/Q do IC-7610 com a DLL da Icom;
- **RTL-SDR por rede (rtl_tcp)**: endereço e opções no campo «Ficheiro ou DLL», por exemplo `192.168.1.20:1234 gain=30 ppm=-2`; vazio = 127.0.0.1:1234;
- **SDRangel** pela API REST.

Os SDR que o NBMODES não controla diretamente controlam-se com o SDRangel.

### Escuta dupla

A partir do mesmo fluxo I/Q o NBMODES pode escutar **duas frequências ao mesmo tempo** (por exemplo MSK144 em 144,360 e FSK441 em 144,370), com dois descodificadores e dois ecrãs MS. Continua a haver uma só transmissão, a partir do rádio.

## Escuta de banda larga HF

**Ferramentas › Escuta de banda larga HF (SDR)…** descodifica muitos canais ao mesmo tempo para encontrar onde trabalham as DXpeditions:

- escreva as frequências separadas por vírgulas, também com o modo (`14.074, 14.080 FT4, 14.090 FT8+FT4`), ou use **Preencher** para um canal a cada 2,8 kHz em todo o segmento digital;
- os modos podem ser FT8, FT4, FT2 ou mistos (FT8+FT4, FT8+FT4+FT2);
- o separador **DX ouvidos** destaca os DXCC novos; os spots para o cluster ou o DXSummit pedem sempre confirmação; o PSK Reporter é opcional e está desligado;
- uma pequena rede neuronal olha para o espectro de cada canal e dá prioridade aos que têm sinal.

**Quantos canais?** Num PC antigo (2 núcleos, 4 GB): no máximo cerca de **8 canais FT8 ou FT4, ou 4 FT2, ou 4 FT8+FT4**. Num PC recente: até 20 canais FT8 ou FT4. Se o PC não acompanhar, a linha de estado diz «N períodos saltados».

# Log e serviços de rede

- **Log ADIF**: como no WSJT-X. «Já trabalhado» lê-se diretamente do log ADIF.
- **QRZ Logbook e Club Log**: *Ficheiro › Log › Envio do log (QRZ, Club Log)*. No fim do QSO é enviado; as credenciais ficam no cofre; se um envio falhar fica numa fila.
- **Opções do JTDX** (desligadas por omissão): distância no comentário do QSO, duplo clique que copia o indicativo, DX Call e Grid vazios à saída.
- **Horário de bandas FT8**: uma tabela de 24 horas UTC com a banda de cada hora; a mudança nunca acontece durante a TX ou um QSO.
- **CALL3.TXT e LoTW**: *Ficheiro › Listas e bases de dados* atualiza o CALL3.TXT e a lista LoTW, também todos os dias, e preenche os locators em falta a partir do G7VRD. O CALL3.TXT instalado com o programa já contém os locators fixos dos logs do IC8TEM (bloco `// [NBMODES-FISSI]`), o vhf.csv e o call3 do JTDX; no primeiro arranque de uma versão nova o seu CALL3.TXT é reescrito uma única vez (o anterior fica em CALL3.bak). As suas entradas manuais ficam acima de tudo.
- **Locators mudados**: quando uma estação transmite um locator diferente do do CALL3 durante pelo menos 3 períodos em 2 minutos diferentes, o NBMODES atualiza-o. Uma pequena rede aprende com os resultados reais e só pode ficar mais exigente.

# Ferramentas de controlo

## Registo detalhado

Cada versão de teste escreve o registo detalhado `NBMODES-verbose.log` na pasta de dados (`%LOCALAPPDATA%\NBMODES-IC8TEM`), com as horas em **UTC**. Contém as características do PC, cada descodificação, cada escolha da sequência automática, do Multi Answer, do Hunt e da fase tardia, cada opção mudada (antes → depois) e as medidas dos recursos. É a primeira coisa a enviar quando algo corre mal.

## Comunicar um problema

**Ajuda › Comunicar um problema…** prepara um zip com o registo detalhado, o ALL.TXT e capturas de ecrã, para enviar ao IC8TEM.

## Recursos

**Ajuda › Recursos (RAM e CPU)…** mostra RAM e CPU de cada processo em percentagem do PC. Acima de 30 % (média de 60 s) dispara um aviso. As mesmas medidas estão no registo (linhas `RISORSE`) a cada 5 minutos.

## Atualizações automáticas

**Ajuda › Atualizações automáticas…**: o NBMODES consulta o GitHub a cada 30 minutos (após um erro de rede tenta de novo passada uma hora) e descarrega a versão nova em silêncio. Só se instala quando a estação está parada: sem TX, Ligar Tx desligado e nenhuma janela aberta durante pelo menos 2 minutos. Depois o NBMODES reinicia com o mesmo rádio.

## Benchmark dos descodificadores FT8

**Ver › Benchmark dos descodificadores FT8…** mostra, para cada período FT8, de onde vem cada descodificação:

| Coluna | Significado |
|---|---|
| Data e hora UTC, banda, MHz, modo | o período |
| Descodificador | *beta8* (descodificador de um fio) ou *multithread* |
| Total | todas as linhas do período |
| b8 passagem 1, 2, 3 e total b8 | as três passagens do descodificador FT8 do WSJT-X 3.3.0-beta8 |
| SD | o descodificador SD do descodificador multithread |
| superldpc | o LDPC do Decodium, quando BP e OSD não bastam |
| BP+OSD | o LDPC normal do descodificador multithread |
| FT8S | o descodificador FT8S do descodificador multithread |
| Outras | recuperação da deriva, NB2, a7, a8 |

As passagens beta8 só existem com o descodificador de um fio; SD, superldpc, BP+OSD e FT8S só com o multithread. Os totais estão no fundo da janela. Os mesmos dados vão para o ficheiro **NBMODES-decoder-benchmark.csv** (ao lado do ALL.TXT, abre-se com o Excel ou o LibreOffice) e para o registo detalhado (linhas `BENCHMARK DECODER`). As descodificações da fase tardia não são contadas aqui: têm as suas próprias linhas `FASE TARDIVA`.

## JTDX em paralelo

**Ferramentas › Testes e comparações › JTDX em paralelo (comparação)**: abre o JTDX sem CAT nem PTT sobre o mesmo áudio e compara as descodificações período a período. Ao fechar tudo volta ao que era.

# Problemas frequentes

| Sintoma | O que verificar |
|---|---|
| Nenhuma descodificação | Cartão Estado: há áudio? Relógio vermelho? (diferença NTP acima de 0,5 s) |
| Descodificações atrasadas, períodos perdidos | *Descodificar › Potência do PC*: deixe a redução de candidatos em Automática; feche outros programas; veja as linhas `NBM decode load level` |
| «CAT: faltam respostas» | Outro programa usa a mesma porta CAT: ligue-o ao servidor rigctld do NBMODES |
| A TX não arranca | Watchdog expirado? Tarde demais no período (acima de 4,5 s em FT8)? Crossband ativo sem split? |
| Banda recusada pelo rádio | O rádio não tem essa banda: escolha outra frequência ou um transverter |
| Linhas AP que chegam atrasadas | É o filtro a priori: espere a confirmação ou baixe o limiar no benchmark |
| A janela não cabe no ecrã | *Ver › Disposição da janela principal › Automática* e, abaixo de 1600×900, *Ecrã pequeno* |
| O programa fecha ou bloqueia | *Ajuda › Comunicar um problema…* e envie o zip |

# Atalhos úteis

| Tecla | Ação |
|---|---|
| F1 | Guia do utilizador do WSJT-X online |
| F2 | Definições |
| F3 | Atalhos de teclado |
| Esc | Parar TX |
| Alt+F1…F6 | Ligar TX e enviar Tx1…Tx6 |
| Ctrl+Shift+P | Vista compacta |

A lista completa está em **Ajuda › Atalhos de teclado** e **Ajuda › Comandos especiais do rato**.

# Agradecimentos

O NBMODES-IC8TEM é software livre (GPL-3.0) de **IC8TEM**, baseado em:

- **WSJT-X** de K1JT, K9AN, G4WJS e a equipa WSJT;
- **JTDX** (cores, filtros, sequência automática, traduções);
- **MSHV** de LZ2HV (Multi Answer, modos meteor scatter, descodificadores FT8/FT4);
- **Decodium** (terceiro descodificador da fase tardia);
- **WSJT-Z** e os seus derivados (Hunt WP+);
- **VU2CPL** (ideias para a base comum);
- **MadModem** de IZ6NNH (recuperação da deriva).

Um agradecimento especial aos **beta testers**:

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Ermanno, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG

e a todos os radioamadores que experimentam as versões de teste e enviam os seus registos.
