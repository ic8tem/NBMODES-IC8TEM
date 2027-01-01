---
title: "NBMODES-IC8TEM — Manual do utilizador"
subtitle: "Versão 1.19.0 · janeiro de 2027"
lang: pt
toc-title: "Índice"
---

# O que é o NBMODES

O NBMODES-IC8TEM é um programa para os modos digitais de radioamador. É baseado no **WSJT-X 3.3.0-beta8** (K1JT e a equipa WSJT) e mantém todos os seus modos e descodificadores. Acrescenta funções retiradas do **JTDX** e do **MSHV** (LZ2HV) e outras escritas especialmente para VHF, meteor scatter, EME e DX em HF.

O programa foi pensado **também para PC antigos**: bastam Windows 7, 4 GB de RAM e 2 núcleos. Cada função pesada adapta-se à potência do PC, e o uso de RAM e CPU vê-se em **Ajuda › Recursos (RAM e CPU)…**.

Em resumo, em relação ao WSJT-X tem:

- uma janela principal redesenhada, com uma coluna de comandos à direita e disposições automáticas para ecrãs pequenos;
- a **fase tardia** FT8/FT4, que relê cada período com outros descodificadores e recupera os sinais mais fracos;
- o **Multi Answer** do MSHV (vários QSO ao mesmo tempo, mensagens compostas) e o **Hunt W&P+**;
- os modos meteor scatter do MSHV (FSK441, JTMS, ISCAT, JT6M) e um **ecrã MS** para os pings;
- chat KST, DX cluster, aircraft scatter, janela EME, rotor, alertas de abertura tropo/Es;
- fontes SDR (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel, KiwiSDR, SpyServer) e **escuta de banda larga** em HF;
- o **filtro a priori**, que retém as descodificações AP duvidosas até serem confirmadas;
- atualizações automáticas com confirmação, um registo detalhado e um botão para comunicar problemas.

Este manual também se abre dentro do programa: **Ajuda › Manual do NBMODES…** mostra uma janela com índice clicável, pesquisa (Ctrl+F) e o botão **Abrir o PDF** para o imprimir.

> **Sobre os nomes.** Neste manual os comandos estão escritos como aparecem em português: *Menu › Submenu › Item*. Noutra língua os nomes mudam, mas a posição é a mesma. Desde a 1.11.0 há um só menu, **☰**, em todas as vistas (também **Ctrl+Shift+M**): *Ficheiro › …* quer dizer *☰ › Ficheiro › …*.

# Novidades da 1.19.0

## Descodificação

- **MSK144:** o descodificador do MSHV trabalha agora também em MSK144, ao lado do descodificador do WSJT-X. E ainda: ajuda dos dois indicativos conhecidos (marca «a2»), procura do sinal fraco por baixo do forte e correção de erros mais profunda. Tudo se junta ao que já se descodificava.
- **FSK441:** uma linha «(N)» inteira com os dois indicativos certos faz avançar o QSO. As linhas sem nada de reconhecível ficam a cinzento. **Não lidos: N** guarda os últimos 20 pings que não foram lidos: com um clique tenta-se de novo.
- **FT8, mais sinais fracos:** mais passagens na fase tardia, as mais pesadas só nos PC rápidos. Os sinais no limite ficam a cinzento com «?»: não iniciam nenhuma resposta automática e não vão para o PSK Reporter.
- **FT8, dB como no WSJT-X:** os relatórios enviados às estações fortes são mais altos do que antes.
- **FT4:** mais uma passagem para os sinais fracos e menos trabalho para o PC. O motor sensível está sempre ligado e não há nada para escolher.
- **QO-100 e satélites:** com a **Recuperação de deriva** ligada recuperam-se os sinais FT8 que deslizam em frequência, a partir de 144 MHz. Desligada por omissão, só para PC rápidos.
- **Q65:** vê-se quantos períodos estão somados na média. Em EME um aviso chega 10, 3 e 1 minuto antes do fim da janela lunar comum.
- **Até que ponto uma linha é segura:** deixe o rato parado sobre uma linha FT8 ou FT4 e a dica diz «segura», «boa» ou «no limite».

## Segurança na transmissão

- **Guarda do PTT** (Windows): um pequeno programa à parte solta o PTT se o NBMODES for abaixo ou for fechado à força.
- **TX sem o operador:** interrompe-se ao fim dos minutos que escolher. Desligado por omissão, em Definições › Geral.
- **Descodificador que não volta a arrancar:** o NBMODES fica aberto, interrompe a TX e tenta de novo após 5, 15 e 60 segundos. Em MSK144 pode continuar a transmitir.
- **Multi Answer** está sempre desligado quando o NBMODES arranca.
- **Fecho durante um QSO:** pode escolher **Fechar no fim do QSO**.
- **Hound:** os minutos de chamada definem-se nas Definições.

## Janelas

- **Menu sempre à vista** (IK0NHT, Pierluigi): a caixa que o ocultava já não existe.
- **Estações já trabalhadas riscadas em todas as mensagens** (IZ8EDJ, Oreste), não só em CQ e 73.
- **Aviso «está a chamá-lo»** (IZ0BTV, Simone): com «CQ: Nenhum» fica no ecrã enquanto alguém o chamar. Se houver vários avisos, aparecem à vez.
- **Dois temas de alto contraste**, preto e branco, e temas escuros mais legíveis.
- **Ctrl e a roda do rato** mudam o tamanho das descodificações. As linhas alternadas estão no menu Ver.
- **Escuta dupla** (IK0NHT): «[S]» marca as linhas ouvidas só pelo SDR. A escuta de banda larga chega também aos 160 e 80 metros.

## Log, rede e ficheiros

- **eQSL, QRZ e Club Log:** sem rede os QSO esperam e seguem sozinhos. **Não enviados**, na janela Log, diz quais faltam e porquê. Depois de uma correção o NBMODES pergunta se quer enviar o QSO de novo.
- **Palavra-passe do eQSL** no porta-chaves do sistema, já não em texto simples. Se voltar a uma versão mais antiga, terá de a escrever de novo.
- **Estados dos EUA por banda:** uma tabela dos estados trabalhados e confirmados, no menu da janela Log.
- **JTAlert e GridTracker** recebem também as linhas ocultadas pelos filtros. Outro programa já não pode fechar o NBMODES.
- **KiwiSDR:** o que ele ouve já não vai para o PSK Reporter nem para o LiveCQ.
- **Ficheiros WAV guardados:** no máximo 5 GB, ou o tamanho que escolher. Da primeira vez chega um aviso três dias antes de se apagar seja o que for.
- **Últimos 10 minutos de áudio** para descodificar de novo. Desligado por omissão.
- **Definições danificadas:** o NBMODES repõe sozinho a cópia de um dia anterior e avisa.
- **Configurações do WSJT-X** que se podem importar como perfis completos.

## Mais leve

- Os motores do MSHV ocupam menos 71-78 MB de memória, e o registo é escrito no disco muito menos vezes.

Estas funções foram testadas num PC, ainda não no ar. Se as usar, diga-nos como correu.

# Novidades da 1.18.0

## QSO e descodificação

- **Multi Answer, TX que ficava desligada** (IZ0BTV, Simone): o NBMODES volta agora sozinho ao CQ, também quando a outra estação não recebe o seu RR73 e repete o relatório. O registo diz porque é que a TX se desligou. O RR73 é enviado de novo logo a seguir, também com «CQ:» desligado.
- **Multi Answer com vários slots** (IW0QOX, Andrea): as estações que já fecharam o QSO recebem 73, não outro RR73.
- **Localizador duvidoso:** em FT8 e FT4 uma marca «⚠» assinala um localizador longe do país do indicativo. A linha mantém-se, mas não conta como quadrícula nova.
- **Indicativo e locator sem CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» já não aparece como Japão; o país é o do indicativo.
- **Duplo clique no 73 de um indicativo composto** (IZ7NLJ): numa linha como «IU5SEY/7 \<E21EIC\> 73» chama-se agora E21EIC. Antes ficava o DX anterior, que recebia o 73.
- **MSK144:** mais uma tentativa nos pings em que a fase do sinal se desloca. Junta-se ao descodificador anterior sem o alterar.
- **FSK441, segundo descodificador (N):** está agora ligado por omissão, e liga-se uma vez também para quem atualiza. Se o desligar, fica desligado.
- **FT8, menos relatórios errados:** desapareceram os que o descodificador trazia do período anterior.
- **Aviso Hound:** uma mensagem avisa se o Hound ou o SuperHound está ligado na frequência de chamada normal de FT8.

## Janelas

- **Janelas que se adaptam melhor:** com o mesmo tamanho o aspeto é sempre o mesmo, e os botões encolhem em vez de saírem da margem.
- **Os mesmos comandos em todas as vistas.** Os de um só modo aparecem apenas nesse modo.
- **Contador de QSO e quadrículas** para o modo em uso.
- **Janela Log ordenada por data e hora** (IC8FAX).
- **Cor em todas as linhas** (IK3BNO, Emiliano): ligada de origem, e uma vez também para quem atualiza.
- **Cascata com a escala em cima** (IC8AIK, Mario): opcional, no botão de linhas e hora do espectro.
- **Temas escuros:** o verde de «já trabalhado» é mais escuro e o texto lê-se.
- **Indicativos entre < > mais pequenos** (IZ7NLJ): uma opção do menu Ver, desligada por omissão. As linhas compridas ocupam menos espaço e o país lê-se melhor.
- **Lista de frequências** (IZ7NLJ): em Definições › Geral escolhem-se o tipo de letra e o alinhamento. A página Frequências tem três separadores internos e os filtros Banda e Modo, e lê-se mesmo a 1024x768.
- **Vista JTDX** (IZ7NLJ): a barra entre as duas janelas de descodificações pode ser arrastada mais para a direita.

## Rádio e SDR

- **Clique no modo** (IK0NHT, Pierluigi): devolve o rádio ao modo de dados se outro programa o deixou em LSB ou CW.
- **IC-7610 como SDR** (IK0XBX): uma única entrada, «IC-7610 (automático)», encontra sozinha o caminho certo.
- **KiwiSDR e SDR em rede:** cole o endereço da página web; ficam guardados os últimos recetores usados e os favoritos.
- **MAP65 e QMAP com mais recetores:** RTL-SDR, Airspy, HackRF, SoapySDR e HPSDR, também com duas antenas. O Linrad funciona como antes. Seguem o rádio mesmo com o SDR na sua saída de FI.
- **Banda larga em separadores** (IK0NHT): HF e 50 MHz, VHF com transverter, MAP65 e QMAP, cada um com os seus canais.
- **MSKMAP, experimental:** um programa à parte que descodifica MSK144 em toda a largura do SDR. Com um duplo clique numa estação o NBMODES vai para lá com o indicativo já preenchido; a TX é o utilizador que a liga.
- **Perfis** (DK5EW): o indicativo e o localizador já vêm preenchidos, e um botão cria o perfil para outro rádio. **Transformar em perfil para um rádio…** dá rádio e áudio próprios a um perfil que só mudava o indicativo.

## Rede e log

- **LiveCQ de N6NU:** pode enviar as suas descodificações e ler as dos outros. Desligado por omissão.
- **DX cluster** (IC8FAX): tipo de letra à escolha, definições na mesma janela, spot automático de cada QSO (desligado por omissão).
- **LoTW** (DD0VF, Steffen): uma data final à escolha, e as opções também se abrem a partir dos Filtros.
- **QRZ e Club Log** (IU8MHG, Gianni): os espaços copiados com a chave são removidos, e a chave pode voltar a ser escrita a partir do menu.
- **Importar QSO do Log4OM e do CQRLOG:** frequência, dia e hora certos. Quem já tinha importado do CQRLOG ou de outro registo SQLite deve apagar esses QSO antes de voltar a importar, senão ficam em duplicado.
- **Estado dos EUA mais exato:** quando uma quadrícula abrange vários estados usa-se o locator de CALL3, e o estado vai também para o log. **Completar os estados dos EUA em falta…**, no menu da janela Log, completa os QSO antigos: primeiro mostra os números e pergunta.
- **Ficheiros WAV guardados** também durante só **1 dia**: Ficheiro › Guardar › Manter os ficheiros WAV guardados.

## Mais leve

- A gravação de CALL3.TXT de hora a hora passa de cerca de 3,5 para 0,3 segundos. O painel de comandos já não é medido de novo a cada início e fim de TX. Fora de FT8 e FT4 são libertados cerca de 50 MB.

Estas funções foram testadas num PC, ainda não no ar. Se as usar, diga-nos como correu.

# Novidades da 1.11.0

A 1.11.0 põe ordem na interface (um só menu ☰ em todas as vistas, os mesmos comandos em todas as vistas, dicas nos menus), traz do JTDX o realce e uma importação das definições muito mais completa, torna seguras as atualizações automáticas e a limpeza dos ficheiros guardados, e acrescenta o rotor nos pontos quentes, KiwiSDR e SpyServer, e janelas de texto para o cluster e para os aviões. Enquanto uma função nova estiver desligada, descodificações, ficheiros e ecrã ficam como antes.

## Como passar para a 1.11.0 (leia isto primeiro)

- **Se tem a 1.9.0 ou a 1.10.0, tem de instalar a 1.19.0 uma vez à mão.** Essas versões não veem o novo pacote de atualização (`.nbmpkg2`). Descarregue o instalador da página de versões (releases) do NBMODES-IC8TEM no GitHub: **x64** (`NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe`) para Windows de 64 bits, **x86** (`NBMODES-IC8TEM-1.19.0-windows-x86-setup.exe`) para Windows de 32 bits, do mesmo tipo que já tinha. Instale-o por cima da versão antiga: as definições e o log mantêm-se.
- **A partir daí, as atualizações são automáticas, com confirmação**: o NBMODES descarrega e verifica sozinho a versão nova, depois pergunta **«Install now?»** (instalar agora?) e só instala quando a estação está parada (ver «Atualizações automáticas» no capítulo **Ferramentas de controlo**).
- O novo nome do pacote protege quem usa a versão de 32 bits: antes arriscava-se a apanhar o pacote de 64 bits e o NBMODES deixava de arrancar.

## Um só menu ☰ e dicas nos menus

- **Um só menu em todas as vistas.** Nas vistas normal e JTDX a barra azul em cima tem só **☰ Menu** (as palavras Ficheiro, Ver, Descodificar… já lá não estão); nas vistas compacta e MSHV há o botão **☰** de sempre. **Ctrl+Shift+M** abre-o em todas as vistas. No topo está **Automation** (automatização: Multi Answer, Caça W&P+, Wait and Pounce, Resposta ao CQ, DXpedition Fox/Hound, Locators e DXCC); por baixo, Ficheiro, Ver, Descodificar, Acessórios, Ferramentas, Perfis e Ajuda, como antes. Os itens de Automation continuam também em Acessórios. Neste manual «Ficheiro › …» quer dizer «☰ › Ficheiro › …». Os atalhos de teclado são os mesmos.
- **Menu tooltips** (dicas nos menus): se parar o rato sobre um item de menu, vê o que ele faz, se o faz transmitir e porque está cinzento. Desligam-se em **☰ › Ver › Menu tooltips** (ligadas por omissão).
- Nas janelas com separadores, os nomes dos separadores já não aparecem cortados.

## As vistas: os mesmos comandos em todo o lado

- **Cada comando é um só em todas as vistas**: Auto Seq, Só CQ, F Tol, «Tx CQ» e Fixar freq. Tx (que na vista JTDX se chama **Tx/Rx Split**) funcionam da mesma maneira em todas as vistas, e as cópias ficam cinzentas quando o comando verdadeiro está cinzento. Se uma vista não mostrar um comando que está ligado, avisa: «⚠ Active, not shown here: …» (ativo, não mostrado aqui).
- **Perfil, Modo e Banda na barra azul**: o **seletor de perfil** (o botão com o nome do perfil, com «+» para criar um perfil novo) está na barra azul em cima, logo a seguir ao título e antes de ☰ Menu. Se a barra azul for estreita demais (janelas com menos de cerca de 900 píxeis), o seletor dá lugar a um botão com o nome do perfil em baixo; nas vistas compacta e MSHV o botão está na faixa de baixo. As filas Modo e Banda podem ser ocultadas com **Ver › Show the Mode and Band rows** (mostrar as filas Modo e Banda) ou com **Definições › Diversos › Mode and Band rows:** (filas Modo e Banda: Automática / Always shown, sempre visíveis / Always hidden, sempre ocultas). Com **Automática** (por omissão) ficam ocultas quando a janela tem menos de 1100 píxeis de largura; quando estão ocultas, aparecem na barra azul as listas pendentes **Modo** e **Banda**, com os mesmos modos e bandas dos botões.
- **Vista normal em janelas pequenas**: abaixo de cerca de 1440×900 a coluna Estado recolhe-se num botão **Estado**; abaixo de 1100 píxeis as janelas das descodificações ficam mais largas.
- **Vista compacta**: com o Multi Answer desligado há a caixa **Commands** (comandos) com os comandos do cartão e, por baixo dos botões, sempre **Vol RX**, **Vol TX** e **Fixar freq. Tx**.
- **Vista JTDX**: o divisor entre as descodificações e a parte direita pode ser deslocado e a posição fica guardada; o cartão Fox vê-se inteiro a 1024×768.
- **Vista JTDX com três colunas**: nos ecrãs de 15" (1366×768, 1280×720) Atividade da banda, Frequência Rx e comandos ficam lado a lado. **JTDX view, two columns** (vista JTDX, duas colunas) é a segunda escolha em **☰ › Ver › Disposição da janela principal**: descodificações lado a lado em toda a largura e comandos numa faixa por baixo. Até 1366 píxeis o cartão do Multi Answer é mais compacto.
- **Janela maximizada no primeiro arranque**: da primeira vez a janela principal abre-se maximizada; depois volta a abrir-se como estava quando a fechou.
- **Vista MSHV**: quando falta espaço, é o espectro que cede primeiro, para que descodificações e comandos fiquem inteiros; ao passar para MSK144 os comandos já não saltam do lugar.
- **Espectro mais estreito**: nos monitores 4:3 a cascata desce até 0-3000 Hz em 1024 píxeis, o cabeçalho passa para duas linhas e há a caixa **Scale** (escala), como no JTDX.
- **Espectro de áudio de 0 a 3000 Hz** por omissão: na primeira abertura o espectro mostra 0-3000 Hz e **Início** fica sempre visível no cabeçalho. A **descodificação**, porém, chega sempre pelo menos aos 4000 Hz: os sinais acima de 3000 Hz são descodificados mesmo que não os veja no espectro.
- **Ecrã MS numa janela à parte**, um terço mais pequena, com o texto do mesmo tamanho.
- **Roda só depois de um clique**: Vol RX, Vol TX, AGC e potência só mudam com a roda do rato depois de um clique no cursor, para não os alterar por engano quando o rato passa por cima.

Veja o capítulo **A janela principal**.

## Fox, Hound, SuperFox e SuperHound em todas as vistas

Submenu **DXpedition (Fox/Hound)** em **☰ › Automation** e em **☰ › Descodificar › Modo**, com uma só escolha assinalada (Desligado, Hound, SuperHound, Fox, SuperFox), mais «Hound automático quando se ouve um Fox» e «Reconhecer o SuperFox no FT8 normal»; um botão vermelho mostra o estado. Com Fox ou SuperFox o Multi Answer desliga-se e volta com o FT8 normal. Ao sair do FT8, Fox e Hound desligam-se sozinhos, juntamente com Ligar Tx.

## Filtros, Bypass, realce e linhas vermelhas

- **Botão Bypass** no cabeçalho da Atividade da banda, em todas as vistas: mostra tudo por um momento; nunca está ligado ao mesmo tempo que Filtros e CQ/73.
- **O mesmo bloco de escuta em todas as vistas**: Profundidade, NB2, ZAP, AGCc, Filtros, Bypass, CQ/73 e **More…** (mais), com o menu **☰ › Descodificar** arrumado nos mesmos grupos (**Signal cleaning**, limpeza do sinal; **Lines to show**, linhas a mostrar; **Dispersão meteórica**). Nenhuma opção foi retirada.
- **Highlight callsigns, grids and countries** (realçar indicativos, quadrados e países), como no JTDX: as linhas que procura aparecem em maiúsculas itálicas, na cor que escolher, sem ocultar nada. Na vista JTDX as três filas «indicativos / quadrados / países» agora realçam em vez de ocultar.
- **Quem o chama está sempre a vermelho**: fundo vermelho e texto preto, em todas as vistas e janelas.
- **Caixas de filtro sem limite de comprimento**, e o nome curto do país também funciona nos filtros DXCC («Germany»).
- O filtro «só CQ/73» também filtra na vista SWL e nas linhas AP confirmadas.

Veja o capítulo **Cores, notificações e filtros**.

## Importação mais completa do JTDX

**☰ › Ficheiro › Importar definições do WSJT-X / JTDX / MSHV…** traz agora do JTDX os dois conjuntos de cores (claro e escuro), os filtros de mensagens, as listas de Procurados, os alertas e o locator até 8 caracteres; com áudio TCI liga também o áudio TX por TCI. Traz ainda os países Procurados (também as entidades WAE), os filtros do JTDX que ocultam indicativos ou países (se estavam ligados no JTDX), **Hide partially transmitted messages** (ocultar as mensagens transmitidas em parte) e o número de passagens FT8. Palavras-passe e tokens nunca são copiados. Veja o capítulo **Instalação e primeiro arranque**.

## Descodificação

- **Indicativos compostos**: uma memória extra no descodificador FT8 multithread, ligada por omissão, encontra mais linhas com indicativos compostos ou «< >».
- **Front end JTDX rc9** e **WSJT-X b8 em complemento**: duas opções experimentais do descodificador FT8, desligadas por omissão.
- **MSK144**: cada ping é descodificado uma só vez, sem linhas duplicadas.
- **Procura do locator** (botão Consultar, Ctrl+L, duplo clique) também para lá de um milhão de linhas do CALL3.TXT: antes, os indicativos a seguir a OM6KDD não eram encontrados.
- **Descodificação pelo menos até 4000 Hz**: também a fase tardia e o segundo canal SDR, que antes paravam nos 3200 Hz.
- **Tx CQ cinzento logo** quando o indicativo passa a composto, também ao fechar as Definições e ao mudar de subperfil; a frequência do CQ só se pode escrever com **Tx CQ** ligado.
- **Dois NBMODES abertos**: as descodificações da fase tardia já não se misturam entre as duas cópias.

## Rádio e CAT

- **TX na mesma frequência do DX**: a nova caixa **Allow TX on the same frequency as the DX** (permitir a TX na mesma frequência do DX), em *Definições › Geral*, caixa **Comportamento**, está **ligada por omissão**, também para quem atualiza. Em FT8 e FT4 deixou de haver a paragem anti-QRM do WSJT-X: se chamar o DX na frequência dele e ele responder a outra estação, a TX continua. A paragem mantém-se em Fox/Hound, nos concursos, com o Hunt W&P+ e com o Multi Answer. Se quiser o comportamento do WSJT-X e do JTDX, desmarque-a. Pedido por IK0NHT.
- **Ligar e desligar o rádio** a partir do programa, como no JTDX: **☰ › Ferramentas › Radio power** (alimentação do rádio) e duas caixas em **Definições › Rádio**.
- **Split «Simular» (Fake It)**: um VFO B que tenha ficado de outro uso já não se torna a frequência de transmissão; a frequência de transmissão é verificada antes do PTT.
- **Sem CAT** o programa recomeça a partir da última frequência usada.
- **ALC**: o limite do Vol TX fica fixo e já não desce com os rádios que enviam o ALC só como 0 ou 100 %.
- **Duplo clique num spot com Ligar Tx ligado**: a banda muda e Ligar Tx desliga-se, para que a mensagem antiga não saia na banda nova.
- No Linux a lista pendente da placa de som é uma lista normal, com barra de deslocamento.
- **Rádios em TCI**: se o programa SDR (ExpertSDR, Thetis…) deixar de responder com a ligação ainda aberta, ou se o áudio RX deixar de chegar, o NBMODES dá por isso, indica-o na barra de estado e volta a ligar-se sozinho a cada 5 segundos; não transmite até a ligação voltar.
- **Um segundo NBMODES no mesmo rádio**: se outro NBMODES já controla o mesmo rádio (mesma porta COM ou mesmo TCI), a segunda cópia arranca **sem CAT, só em escuta**: recebe o áudio, não controla o rádio e não transmite. As definições não mudam.
- **CAT bloqueado no driver**: se o rádio não responder durante 45 segundos, um aviso diz o que fazer (desligar o cabo USB durante alguns segundos); o NBMODES volta a ligar-se sozinho. A ligação **Detalhes** na caixa vermelha mostra as últimas mensagens do Hamlib, e o erro do Hamlib é escrito numa só frase.
- **Cópia bloqueada no arranque**: se uma cópia do NBMODES ficou bloqueada ao fechar, no arranque pode fechá-la e arrancar normalmente.
- **Relógio corrigido sozinho**: se o relógio do PC estiver adiantado ou atrasado, o NBMODES mede-o com o servidor NTP (ou, se nenhum servidor responder, com o DT médio das descodificações) e corrige até 3 segundos na receção e na transmissão, sem tocar no relógio do Windows. Veja «Relógio e período» no capítulo **A janela principal**.

## Log

- Depois de cada QSO registado, a barra de estado diz «QSO com … registado (banda modo)».
- Frequência RX do log calculada com o áudio RX, e campo da frequência TX na janela de registo do QSO: ideias de PA1HD para o QO-100.
- A janela do log é atualizada depois de cada QSO.

## SDR, escuta de banda larga, cluster e aviões

- **KiwiSDR** (I/Q e áudio) e **SpyServer**: recetores de rede, só receção.
- Separador **DX alerts** (alertas DX) na escuta de banda larga HF: uma linha por cada DX a chamar, com as bandas e os modos em que é ouvido.
- **Escuta dupla SDR + rádio** com contadores certos e um travão para os recetores distantes.
- **ExtIO da mesma arquitetura do programa**: o NBMODES de 64 bits (x64) carrega DLL ExtIO de 64 bits, o NBMODES de 32 bits (x86) carrega DLL ExtIO de 32 bits (quase todas as feitas para o HDSDR). Uma DLL da arquitetura errada dá uma mensagem clara: instale o NBMODES da mesma arquitetura da DLL.
- Janela **Telnet cluster** com o texto do servidor, e janela **Aircraft data** (dados dos aviões) com cada troca com airplanes.live, VHF e Superiori e OpenSky.
- Segundo canal e canais largos numa thread à parte: cerca de um quarto menos de CPU com quatro canais ou mais.

## O rotor e a janela «Station»

- **☰ › Ferramentas › Station (rotator, power, SWR)…** (estação: rotor, potência, ROE): rotor (rodar, parar, apontar ao DX, caminho longo) e medidor de potência do rádio numa só janela.
- **Rotor nos pontos quentes A/B** nos modos meteor scatter, com o lado escolhido no início do sked.

## Macros como no MSHV

As macros Tx1–Tx7 como no MSHV, também para MSK144, FT8, FT4, Q65 e JT65, estão no separador **Macros Tx** das Definições; **☰ › Ferramentas › MS macros (as MSHV)…** (macros MS como no MSHV) abre esse separador. As macros por omissão dão as mesmas mensagens de antes.

## Memória nos PC com pouca RAM

- **Cascata e placa gráfica**: com algumas placas gráficas, a cascata desenhada pela GPU ia ocupando cada vez mais memória. Agora o NBMODES dá por isso, passa o desenho para o processador e indica-o na barra de estado. Com **☰ › Ver › Aparência › Desenho da cascata e do espetro › Automático (GPU se adequada)** volta a experimentar a GPU passados 7 dias; com **Sempre com a GPU** fica na GPU.
- **Histórico dos painéis**: nos PC com 4 GB de RAM ou menos, os painéis das descodificações guardam as últimas 1000 linhas (2000 até à 1.13; na versão de 32 bits com mais de 4 GB são 2000), para que a memória não cresça nas sessões longas.
- **CALL3.TXT mais rápido**: é lido numa fração de segundo, a fase tardia não guarda uma segunda cópia dele na memória, e o ficheiro é gravado no máximo uma vez por hora e ao fechar.

## Fecho, bloqueios e registos

- **Acabaram os bloqueios ao fechar**: o rádio é esperado no máximo 10 segundos e o CALL3.TXT é escrito em segundo plano; o NBMODES fecha mesmo que o rádio ou uma ligação não respondam.
- **Aviso de bloqueio**: se o NBMODES ficar parado durante 60 segundos, uma janela «NBMODES is not responding» (o NBMODES não responde) di-lo e prepara no Ambiente de Trabalho um ficheiro zip de suporte para enviar ao IC8TEM. Pode escolher **Wait** (esperar) ou **Fechar**.
- **«Preparing the callsign list…»** (a preparar a lista de indicativos…): esta linha aparece na barra de estado enquanto o NBMODES relê a lista de indicativos, para que não pareça bloqueado.
- **Registos detalhados**: os últimos 30 dias são mantidos, depois apagam-se sozinhos.

## Atualizações e ficheiros guardados mais seguros

- **Atualizações com confirmação**: só versões oficiais, nenhum token para criar, nunca durante a transmissão, uma só cópia descarregada, uma cópia de segurança antes de instalar e regresso à versão anterior se algo correr mal.
- **Limpeza dos ficheiros guardados**: «Remover ficheiros guardados após 30 dias» e «Manter os ficheiros WAV guardados» apagam só os ficheiros com os nomes que o próprio programa lhes dá; antes, a primeira opção apagava tudo o que fosse antigo na pasta.
- **Verificação das atualizações no máximo uma vez por dia**: o NBMODES não consulta o GitHub em cada arranque; **Verificar agora** verifica sempre logo.
- **Ecrã inicial**: se marcou **Do not show this again** (não mostrar outra vez), volta a aparecer uma vez com cada versão nova; agora a caixa aceita sempre o clique.

## Últimas novidades da 1.11.0

- **Em PC que não dão conta** (ponto 490): a primeira descodificação vai até 3000 Hz em vez de 4000, depois reduzem-se os ciclos e a sensibilidade; volta sozinha a 4000 Hz quando o PC volta a ter folga. Veja «PC lentos: redução de candidatos» no capítulo **Descodificação**.
- **Vista JTDX** (ponto 500): por baixo de **Consultar** e **Adicionar** lê-se o azimute e a distância do DX (**Az** e **km**; nos modos MS também **HOT** e **El**), como no JTDX. Os botões Tx1–Tx6 podem ler-se com a janela estreita, e a janela separada **Estado e descodificação** abre-se junto da principal.
- **Vista compacta: «Quem me recebe»** (ponto 503): com o Multi Answer desligado, o seu cartão mostra **Quem me recebe**, as últimas estações que o receberam segundo o PSK Reporter (indicativo, dB, distância, minutos atrás); «recentes/distantes» muda a ordem e ⧉ abre a lista completa, que também está em **Janelas › Estações que me recebem (PSK Reporter)**.
- **Sem realces vermelho e azul** (ponto 502): os realces vermelho (indicativo do DX) e azul (locator do DX) herdados do WSJT-X Improved foram retirados em todas as vistas; as duas caixas já não estão nas Definições.
- **Multi Answer** (ponto 499): uma estação tirada da fila que nunca responde é deixada depois de 3 chamadas; a que já respondeu segue «Tentativas por slot antes de o deixar». Se voltar a chamar, regressa à fila. Se mudar de banda com o botão do rádio, o Multi Answer e o Hunt W&P+ param.
- **FT-847** (ponto 504): marque **Ler e mostrar PWR e SWR** (Definições › Rádio) e ponha a tecla METER do rádio em PO: em TX o NBMODES mostra a potência como o JTDX (watts indicativos). A potência do FT-847 não se pode regular por CAT: em vez do cursor **Potência** há o texto «Potência: no rádio».
- **Porta CAT** (ponto 499): se a porta COM do CAT desaparecer, volta a ligar-se sozinha quando regressar (a TX fica desligada). O NBMODES corrige um modo do rádio errado (ponto 497). **Testar CAT** numa cópia só de escuta fica a vermelho («Rádio já em uso») (ponto 491).
- **Ajuda e primeiro arranque** (ponto 491): **Ajuda › Mostrar de novo o ecrã inicial**; no primeiro arranque de uma versão nova aparece uma janela pequena com as novidades e **Abrir o manual**, uma só vez; o segundo ecrã MS tem as suas próprias definições; a importação do JTDX traz também o ligar e desligar do rádio (RigPower); o zip de suporte chama-se `NBMODES-support-…zip`.
- **Bloqueado a transmitir** (ponto 494): se o NBMODES ficar bloqueado mais de 15 segundos enquanto transmite, larga sozinho o PTT e o áudio e desliga o **Ligar Tx**: a transmissão não recomeça até o ligar de novo.
- **Disco** (ponto 494): os registos detalhados não passam de 200 MB no total; com menos de 500 MB livres no disco, o NBMODES apaga os WAV guardados com mais de um dia (nunca os do último dia).
- **Áudio e suspensão** (ponto 495): áudio parado: aviso aos 5 s e nova tentativa; depois de uma suspensão desliga o Ligar Tx e volta a ligar rádio e áudio (uma correção do relógio não é uma suspensão); porta UDP já ocupada: uma janela propõe portas novas ou procura outras.
- **Autorreparação** (ponto 496): um descodificador que se fecha reinicia-se sozinho; um log ADIF bloqueado: ficheiro de reserva e nova tentativa; as janelas fora do ecrã voltam ao ecrã. Se o antivírus puser em quarentena o descodificador ou uma das suas DLL, o NBMODES não se fecha: um aviso diz que ficheiro falta e como o recuperar (ou reinstalar), com **Tentar novamente**; enquanto falta, um texto vermelho fixo lembra-o e um clique nele volta a abrir o aviso.
- **Memória, ALL.TXT, duplicados, .ini** (pontos 497 e 499): a versão de 32 bits com pouca memória liberta alguma e avisa uma só vez; o ALL.TXT é um ficheiro por mês; um QSO duplicado é registado na mesma com um aviso; um .ini de definições danificado é substituído sozinho pela cópia de segurança.
- **Testes (`--test-mode`)** (ponto 492): o NBMODES não descarrega nada da internet (CALL3, LoTW, cty.dat, Hamlib, amostras, calendário das DXpedições). Os locators aprendidos vão para `CALL3-in-attesa.txt` e para o CALL3.TXT ao fechar; um CALL3.TXT com blocos duplicados no fim limpa-se sozinho sem perder entradas; as entradas manuais, fixas e do cluster já não mudam com os spots.

### Usar o JTAlert com o NBMODES-IC8TEM

O JTAlert ainda não conhece o NBMODES-IC8TEM pelo nome: ao arrancar procura o WSJT-X (`wsjtx.exe`) e toma a porta UDP das suas definições. Por isso é preciso arrancar o WSJT-X uma vez, antes do NBMODES.

1. No WSJT-X, Definições › Relatórios, anote o endereço e a porta do «Servidor UDP» (normalmente `127.0.0.1` e `2237`); deixe ligado «Aceitar pedidos UDP».
2. No NBMODES, no mesmo separador: **o mesmo endereço e a mesma porta**, «Aceitar pedidos UDP» ligado e «Identificar-se como WSJT-X via UDP» ligado. Feche o NBMODES.
3. Arranque o WSJT-X e depois o JTAlert; espere até ele se ligar.
4. Feche o WSJT-X; **deixe o JTAlert a funcionar**.
5. Abra o NBMODES: passados alguns segundos o JTAlert recebe as descodificações, os alertas e os QSO registados, e com um duplo clique num indicativo no JTAlert responde-se-lhe no NBMODES.

Nunca use o WSJT-X e o NBMODES ao mesmo tempo na mesma porta UDP nem com o mesmo rádio. A porta tem de ser a mesma nos dois e o JTAlert só a lê ao arrancar: se a mudar, feche tudo e comece de novo. Se reiniciar o JTAlert, repita os passos 3-5. Deixe ligado «Identificar-se como WSJT-X via UDP». Com `--rig-name`, use o mesmo nome nos dois. O JTAlert 2.100 e posteriores não funcionam no Windows 7 nem no 8.

## Agradecimentos desta versão

Agradecemos aos autores das ideias dos filtros **NB2** (NR0V, LZ2HV, DL2FW) e **ZAP** (K1JT e o WSJT Development Group), a PA1HD pelas ideias para o QO-100 e aos testers que experimentaram esta versão: IK0LYL, IZ1DNQ, IU1MJS, IW1ACL, IV3DXW, IK3BNO, IZ0BTV, IK5AEQ, IK3JLT, IC8FAX, IZ7AUH, IT9RWB, IW1DQS, IZ0JNY e aos outros. Os testers também estão no capítulo **Agradecimentos**.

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

1. Execute o instalador `NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe` (Windows de 64 bits) ou `…-windows-x86-setup.exe` (Windows de 32 bits) e siga os passos. O NBMODES instala-se ao lado do WSJT-X e do JTDX sem lhes tocar: pastas, definições e logs ficam separados. Se tem a 1.9.0 ou a 1.10.0, leia «Como passar para a 1.11.0».
2. O instalador não contém a API do SDRplay nem a DLL da Icom para ExtIO: se precisar delas, descarregue-as dos sites dos fabricantes.
3. No primeiro arranque corre o **teste de aceitação automático**: verifica áudio, CAT, o descodificador com ficheiros WAV de teste, pastas e rede, e escreve o resultado no registo detalhado (linhas `COLLAUDO`). Nunca transmite.

## O ecrã inicial e a janela principal no primeiro arranque

Enquanto o NBMODES arranca aparece o **ecrã inicial**. Se marcar **Do not show this again** (não mostrar outra vez) deixa de o ver, mas desde a 1.11.0 volta a aparecer **uma vez com cada versão nova**. No primeiro arranque a janela principal abre-se **maximizada**; depois volta a abrir-se como estava quando a fechou.

## Primeiro arranque guiado

No primeiro arranque uma janela propõe, passo a passo:

- **importar as definições** do WSJT-X, JTDX ou MSHV (**Ficheiro › Importar definições do WSJT-X / JTDX / MSHV…**). Os ficheiros dos outros programas são só lidos: vê uma pré-visualização e as definições aplicam-se quando carrega em OK. Do JTDX traz também as cores (claro e escuro), os filtros de mensagens, as listas de Procurados, os alertas e o locator até 8 caracteres, os países Procurados (também as entidades WAE, como IT9 Sicília), os filtros do JTDX que ocultam indicativos ou países (só se estavam ligados no JTDX: os indicativos vão para a Ignore List, os países para os filtros DXCC), **Hide partially transmitted messages** (ocultar as mensagens transmitidas em parte) e o número de passagens FT8; palavras-passe e tokens nunca são copiados;
- **importar o log** do QLog, Log4OM, CQRLOG ou de um ficheiro ADIF (**Ficheiro › Log › Importar QSOs**). O log original nunca é alterado;
- verificar **indicativo, locator e placa de som**. Se faltar a placa de som, um aviso di-lo logo.

Para refazer tudo desde o início use **Ficheiro › Reconfiguração guiada…**, que percorre os mesmos passos.

## Perfis de estação

Se usa vários rádios ou estações, cada configuração do WSJT-X é um **perfil**. O menu **☰ › Perfis** lista-os: o ativo está assinalado e os outros ativam-se com um clique (rádio, áudio e todas as definições do perfil mudam juntos).

Os **subperfis por indicativo** são outra coisa: mudam só o indicativo e o locator (por exemplo IC8TEM em casa e IC8TEM/P em portátil), e as descodificações ficam. Nas vistas normal e JTDX escolhem-se no **seletor de perfil** da barra azul em cima, logo a seguir ao título: o seu menu lista os perfis (o visto está no ativo) com **New profile…** (novo perfil), **Edit this profile…** (editar este perfil) e **Delete this profile…** (apagar este perfil), e o **«+»** ao lado cria um novo. Se a barra azul for estreita demais (janela com menos de cerca de 900 píxeis), o seletor dá lugar a um botão com o nome do perfil em baixo; nas vistas compacta e MSHV o botão está na faixa de baixo. A mudança é recusada enquanto transmite ou tem um QSO a meio.

# A janela principal

## As zonas da janela

- **Atividade da banda** (à esquerda): todas as descodificações do período.
- **Frequência Rx**: as linhas da sua frequência de receção e do QSO em curso.
- **Cartão de comandos**: mensagens Tx1–Tx6, frequência, relógio, botões grandes (Ligar Tx, Parar Tx, Monitorizar, Sintonizar), volumes RX e TX.
- **Coluna da direita**: os cartões recolhíveis **Estado**, **Filas e listas**, **Descodificar**, FT8 Activity e Filtros. Arraste a faixa da margem para a alargar ou estreitar; duplo clique para voltar à largura automática.
- **Botões de modos e bandas**: em cima ou à direita em coluna (**Ver › Bandas e modos à direita**). Com **Ver › Botões de modo e banda…** escolhe que botões mostrar. Se as filas não couberem, ou com **Ver › Show the Mode and Band rows** (mostrar as filas Modo e Banda) desligado, **Modo** e **Banda** passam a listas pendentes na barra azul em cima (*Definições › Diversos › Mode and Band rows:*, filas Modo e Banda: Automática / Always shown, sempre visíveis / Always hidden, sempre ocultas; Automática oculta as filas quando a janela tem menos de 1100 píxeis de largura).
- **Espectro**: por omissão mostra 0-3000 Hz; a descodificação continua a chegar pelo menos aos 4000 Hz (também a fase tardia e o segundo canal SDR; o limite inferior segue **Início**).

## Disposição automática e ecrãs pequenos

**Ver › Disposição da janela principal** oferece três opções:

- **Automática**: o NBMODES escolhe a disposição segundo a largura e a altura da janela;
- **Atividade da banda em toda a altura**: descodificações à esquerda em toda a altura, comandos à direita;
- **Clássica**: a disposição do WSJT-X.

No mesmo menu, na parte das vistas, escolhe a vista: **Vista normal**, **Vista compacta**, **Vista MSHV** ou **Vista JTDX**. Desde a 1.11.0 os comandos são os mesmos em todas as vistas; um comando que está ligado mas que a vista não mostra aparece na lista «⚠ Active, not shown here: …» (ativo, não mostrado aqui).

A **Vista JTDX** é como no JTDX: Atividade da banda à esquerda em toda a altura, os comandos acima e abaixo da Frequência Rx, com botões estreitos. Desde a 1.12.0 já não existem as formas de três e de duas colunas.

Se a disposição escolhida não couber na janela, o NBMODES usa a mais próxima que cabe e escreve-o no registo (linha «Disposizione finestra»).

### Vista compacta (dois NBMODES lado a lado)

**Ver › Vista compacta** (Ctrl+Shift+P) serve para ter dois NBMODES um ao lado do outro num ecrã de 1920×1080, por exemplo um por rádio. Em vez da barra de menus e dos botões há uma só linha:

- **☰** abre o menu, o mesmo de todas as vistas (também com Ctrl+Shift+M), com **Automation** (automatização) no topo;
- o **nome da instância** (o dado com `-r`, por exemplo `nbmodes.exe -r "IC-9700"`) na sua cor; a cor é também a margem superior da linha e muda-se com **Ver › Cor da instância…**;
- as listas pendentes **Banda** e **Modo**, depois frequência, hora UTC, período TX, nível de áudio e estado do CAT.

A Atividade da banda ocupa toda a altura à esquerda; à direita ficam Frequência Rx, o cartão de comandos e por baixo **Multi Answer** (desligado: um cartão pequeno com **Ligar**); com o Multi Answer desligado há a caixa **Commands** (comandos) com os comandos do cartão e, por baixo dos botões, sempre **Vol RX**, **Vol TX** e **Fixar freq. Tx**. Os cartões Estado, Filas e listas e Descodificar, a legenda e os botões desaparecem. Em WSPR a coluna dos cartões fica. Carregue de novo em Ctrl+Shift+P para voltar à janela completa.

Em ecrãs menores que 1600×900, **Definições › Geral › Ecrã** tem o item **Ecrã pequeno**: botões e campos mais finos e o tipo de letra MS Shell Dlg 2 a 8 pontos. Com **Automática** decide o programa no arranque.

## Cartão Estado

O cartão **Estado** mostra numa grelha: rádio e CAT, TX, potência e ROE, atividade em curso, última transmissão, Doppler, rede, áudio, uso de RAM e CPU. Se o rádio não responder, se o áudio faltar mais de 10 segundos ou se o CAT perder respostas, o aviso aparece aqui e não numa janela pop-up.

## Relógio e período

- O grande **relógio UTC** mostra a hora do PC. A diferença em relação ao servidor NTP («NTP +0.03 s», por omissão `pool.ntp.org`, muda-se com o botão direito) está na faixa em baixo à direita e fica vermelha acima de ±0,5 s.
- **Correção automática do relógio** (desde a 1.11.0): o NBMODES mede o relógio com o servidor NTP (ou, se nenhum servidor responder há mais de 30 minutos, com o DT médio das descodificações FT8/FT4) e **corrige-o sozinho** até ±3 s, um passo por período, nunca enquanto transmite ou sintoniza. Desloca só os seus próprios períodos (receção, transmissão, hora UTC das descodificações); o relógio do Windows não é tocado. A correção não é guardada. Uma pequena janela em cima à direita da janela principal avisa sem bloquear nada, por exemplo «⚠ Relógio adiantado 0.72 s (NTP)», com os botões **Correct … s** (corrigir … s) e **Remove correction** (remover a correção) e a caixa **Corrigir automaticamente**. Se o relógio estiver errado em mais de 3 s, diz-lhe para acertar a hora do Windows (*Definições › Data e hora › Sincronizar agora*).
- **Clique direito na diferença NTP** na faixa de baixo: **Corrigir automaticamente** (ligado por omissão; desligado, o NBMODES só avisa), **Remove correction (… s)** (remover a correção) e **Servidor NTP...** para escolher outro servidor.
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
- **Radio power** (alimentação do rádio): **☰ › Ferramentas › Radio power** liga e desliga o rádio, como no JTDX (duas caixas em *Definições › Rádio*).
- Com o split **«Simular»** (Fake It), um VFO B que tenha ficado de outro uso já não é tomado como frequência de transmissão.
- **Desvios dos transverters**: em **Definições › Frequências**, para cada banda, com desvios RX e TX separados (coluna *Offset TX*; vazia = como RX).
- Se uma banda for **recusada pelo rádio** (por exemplo 144 MHz num equipamento só HF), aparece logo um aviso e a frequência continua editável.
- **Erros isolados do CI-V** (IC-7300 e semelhantes): o Hamlib tenta três vezes antes de fechar o controlo. Conselho: *CI-V Transceive* desligado e nenhum outro programa na mesma porta CI-V.
- **Rádio que não responde** (desde a 1.11.0): a caixa vermelha «Erro de controlo do rádio» tem as ligações **Definições**, **Procurar definições CAT…** e **Detalhes** (as últimas mensagens do Hamlib). Se o rádio não responder durante 45 segundos (a ligação está bloqueada dentro do driver da sua porta), um aviso diz-lhe para desligar o cabo USB do rádio durante alguns segundos (ou para desligar e voltar a ligar o rádio); o NBMODES volta a ligar-se sozinho a cada 5 s, depois do primeiro minuto a cada 30 s, e a transmissão fica desligada até a voltar a ligar.
- **TCI** (desde a 1.11.0): se o programa SDR deixar de responder com a ligação ainda aberta, o NBMODES volta a pedir o áudio RX passados 10 segundos e, passados 20 segundos sem sinais de vida, fecha a ligação e volta a ligar-se sozinho a cada 5 segundos, nunca enquanto transmite. A caixa «TCI connection lost» (ligação TCI perdida) indica-o; nada é transmitido até a ligação voltar.
- **Fecho e cópia bloqueada**: ao fechar, o NBMODES espera pelo rádio no máximo 10 segundos. Se no arranque seguinte uma cópia anterior ainda estiver bloqueada, o botão **Close the stuck copy and start normally** (fechar a cópia bloqueada e arrancar normalmente) fecha-a.

### Vários programas no mesmo rádio

O NBMODES oferece um **servidor rigctld** (127.0.0.1:4532) e um **servidor TCI** (ws://127.0.0.1:41001) para outros programas: **Ferramentas › Servidores para outros programas**. É melhor do que um repartidor de portas: se o NBMODES vir na sua porta CAT respostas destinadas a outro programa, indica-o no cartão Estado («CAT: faltam respostas»).

**Dois NBMODES no mesmo rádio: só escuta** (desde a 1.11.0). Se abrir um segundo NBMODES com o mesmo rádio (mesma porta COM, ou mesmo endereço, porta e recetor TCI), aparece a caixa «Radio already in use» (rádio já em uso) e a segunda cópia arranca **sem CAT, só em escuta**: recebe o áudio (com áudio TCI nem isso), não controla o rádio e não transmite; Ligar Tx, Sintonizar e CQ ficam cinzentos. As suas definições não mudam: para controlar o rádio a partir daí, feche o outro NBMODES e reinicie este. Não se aplica a rigctld, Omni-Rig, DX Lab, HRD e FLRig, que já partilham o rádio; RX1 e RX2 do mesmo rádio TCI não se bloqueiam um ao outro.

## Áudio

Como no WSJT-X. Além disso, o cartão Estado tem um indicador do nível de entrada e avisa se o áudio faltar. Os volumes **Vol RX** e **Vol TX** estão na fila dos botões grandes; o valor em dB pode escrever-se à mão. **Vol RX**, **Vol TX**, AGC e potência só mudam com a roda do rato depois de um clique no cursor.

## Geral: sequência automática

- **Watchdog de TX**: minutos de transmissão sem intervenção após os quais a TX para. O mesmo valor está também na janela principal.
- **Repetições sem resposta** e **depois CQ**: após quantas transmissões da mesma mensagem sem resposta a sequência automática desiste (4 por omissão, 0 = nunca). Com *depois CQ* desligado (por omissão) a transmissão para (Ligar Tx desligado, o indicativo DX fica); com *depois CQ* ligado o DX é apagado e o programa volta ao CQ. Vale com *Auto Seq* ligado, não com Multi Answer, Fox/Hound e concursos.
- **MS: desistir após**: nos QSO aleatórios em meteor scatter (MSK144, FSK441, JTMS, ISCAT, JT6M), com Auto ligado, após quantos minutos sem um ping da estação chamada o programa volta ao CQ (10 por omissão, 0 = nunca).
- **Allow TX on the same frequency as the DX** (permitir a TX na mesma frequência do DX; caixa **Comportamento**, ligada por omissão): em FT8/FT4, se chamar o DX na frequência dele e ele responder a outra estação, a TX continua. Desligada: a TX para, como no WSJT-X e no JTDX. Fox/Hound, concursos, Hunt W&P+ e Multi Answer mantêm a paragem.
- **Filtragem do log** (sob os dados da estação): «Usar o indicativo atual» e «Filtrar o log a partir da data/hora». Garantem que só os QSO certos contam como «já trabalhados».

## Log e LoTW

Utilizadores LoTW: um indicativo conta como utilizador LoTW se enviou há menos de N dias **ou** depois de uma data escolhida. A marca LoTW no fim da linha liga-se em **Ver › Aparência**.

# Descodificação

## FT8 e FT4 em três tempos

O NBMODES descodifica cada período FT8 em três momentos:

1. **descodificações antecipadas** por volta de 11,8 e 13,5 s, para ver logo os sinais fortes;
2. **descodificação final** por volta de 14,7 s, a que guia a sequência automática;
3. **fase tardia** (*Descodificar › Fase tardia FT8/FT4*): durante o período seguinte, num processo separado, o mesmo áudio é relido pelo descodificador beta8 e pelo MSHV. As linhas encontradas assim têm **(L)** na coluna das anotações e passam por um filtro contra falsas descodificações (formato, ALLCALL7/CALL3, indicativos ouvidos na última hora).

A fase tardia é **automática**: desliga-se se a descodificação final chegar atrasada ou o PC estiver no limite, e volta a ligar-se quando tudo regressa a tempo. As linhas `FASE TARDIVA` do registo dizem o que fez. Nos testes deu cerca de 4 % mais linhas em FT8.

As linhas tardias clicam-se como as outras. Se uma linha tardia for uma resposta para si e chegar **dentro de 3 segundos** do início do período (1,8 s em FT4), o Multi Answer responde logo neste período.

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

### Como funciona, passo a passo

Uma mensagem FT8 ou FT4 tem 77 bits: 29 para o primeiro indicativo, 29 para o segundo e 19 para o resto (reporte, locator, RR73 e tipo de mensagem). Quem transmite acrescenta 14 bits de controlo e 83 de correção: 174 ao todo. O descodificador trabalha assim:

1. Primeiro tenta sem ajuda. Se conseguir, a linha sai sem sigla.
2. Se não conseguir, supõe uma parte da mensagem, por exemplo os dois indicativos, como se a tivesse recebido na perfeição, e procura só o resto.
3. Verifica o resultado: tem de concordar com o sinal e com os 14 bits de controlo. Se não, não sai nada. O controlo pode enganar-se: por acaso passa uma tentativa em 16 384, e as tentativas são muitas. É daí que vêm as linhas falsas.
4. Se a verificação passar, a linha sai com a sigla da ajuda usada.

| AP | Bits supostos | Bits a ler |
|---|---|---|
| **a1**, **a2** | 32 | 45 |
| **a3** | 61 | 16 |
| **a4**, **a5**, **a6** | 77 | nenhum: só verifica se essa mensagem está lá |

Segundo os autores do WSJT-X, o AP faz ganhar até 4 dB, com mais algumas descodificações falsas. **a7** e **a8** trabalham de outro modo: comparam o sinal com uma lista de mensagens completas e ficam com a mais parecida.

### Que ajudas tenta em cada momento do QSO

Depende da mensagem escolhida (Tx1…Tx6), porque é por ela que o descodificador sabe que resposta esperar:

| Mensagem escolhida | FT8, multithread | FT8, WSJT-X | FT4 |
|---|---|---|---|
| Tx6 (CQ) | a1, a2, a3 | a1, a2 | a1, a2 |
| Tx1, Tx2 | a1, a3 | a2, a3 | a2, a3 |
| Tx3 | a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx4 | a2, a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx5 (73) | a1, a2 | a1, a2, a3 | a1, a2, a3 |

a3, a4, a5 e a6 precisam do indicativo do DX na sua caixa. a7, a8 e a9 têm regras próprias, na tabela das siglas.

### Quando o AP não pode ajudar

- **Caixa do DX vazia ou errada.** Vazia: a3…a6 não são tentados. Errada: o descodificador procura a estação errada, e uma linha falsa traria exatamente esse indicativo. Limpe a caixa no fim do QSO.
- **Longe da sua frequência.** a3…a6 só são procurados perto da sua frequência RX (em FT8 também TX): se o DX se deslocou, desloque-se também.
- **Ativar AP desligado**, ou indicativos compostos: com o descodificador do WSJT-X algumas ajudas não são tentadas.

### Como avaliar uma linha AP

Olhe para a parte **lida**, não para a suposta: em «IC8TEM K1ABC R-15 a3» o descodificador só leu «R-15». Confie se a estação já lá estava, com frequência e DT parecidos, e se a mensagem é a que espera nesse ponto do QSO. Duvide de um indicativo nunca ouvido, de um locator que não condiz com o país ou de um DT estranho. Na dúvida espere mais um período: uma mensagem verdadeira costuma repetir-se, uma falsa quase nunca.

### O que quer dizer cada sigla

A sigla diz **o que o descodificador deu como conhecido**: essa parte da mensagem não a leu do sinal, supô-la. O resto (os «???») leu-o de facto. Quanto mais partes dá como conhecidas, mais sinais fracos aparecem, mas mais fácil é a linha estar errada.

Em FT8 trabalham dois descodificadores: o **multithread** (por omissão, vem do JTDX) e o do **WSJT-X** (com o multithread desligado). Procuram as mesmas coisas, com algumas diferenças escritas na tabela. Nos exemplos o seu indicativo é IC8TEM e na caixa DX Call está K1ABC (locator FN42).

| Sigla | O que dá como conhecido | Quando aparece | Quanto confiar, exemplo |
|---|---|---|---|
| **a1** | «CQ ??? ???»: só que é um CQ (nos concursos «CQ TEST», «CQ FD», «CQ RU», «CQ WW») | quando chama CQ ou não está em QSO, e depois do seu 73; com o multithread também quando chama um DX ou lhe envia o relatório | bastante: indicativo e locator são lidos do sinal; verifique um indicativo que nunca ouviu. `CQ K1ABC FN42 a1` |
| **a2** | «IC8TEM ??? ???»: o seu indicativo no início | com o multithread só nos 2 minutos após uma transmissão sua; com o WSJT-X quando chama CQ, chama um DX, envia o relatório ou o 73 | bastante: alguém o está a chamar, mas o indicativo dessa estação é lido de um sinal fraco: verifique-o. `IC8TEM K1ABC FN42 a2` |
| **a3** | «IC8TEM K1ABC ???»: o seu indicativo e o do DX | durante o QSO, com um indicativo normal (sem `/` estranhas) na caixa DX Call, só perto da sua frequência RX ou TX: até 5 Hz em HF, 15 Hz em 6 e 4 m, 50 Hz a partir de 144 MHz (com o WSJT-X sempre 50 Hz) | boa: falta ler só o relatório, o R ou o locator. `IC8TEM K1ABC R-15 a3` |
| **a4** | a mensagem inteira «IC8TEM K1ABC RRR» | depois de ter enviado o R e relatório (Tx3) ou RRR/RR73 (Tx4), à mesma distância da RX ou TX que a3 | o descodificador só verifica se essa mensagem lá está: em geral certa, mas num sinal fraquíssimo pode ser falsa. `IC8TEM K1ABC RRR a4` |
| **a5** | a mensagem inteira «IC8TEM K1ABC 73» | como a4 | como a4. `IC8TEM K1ABC 73 a5` |
| **a6** | a mensagem inteira «IC8TEM K1ABC RR73» | como a4 | como a4. `IC8TEM K1ABC RR73 a6` |
| **a7** | os dois indicativos de uma linha descodificada 30 s antes (mesmo período, par ou ímpar), na mesma frequência e com o mesmo DT. O descodificador experimenta todas as continuações possíveis (relatório, R e relatório, RRR, RR73, 73, locator) e fica com a mais clara; se a linha anterior era um CQ, experimenta só o mesmo CQ. Vale para todas as estações, não só para o seu QSO | só FT8. Normalmente da fase tardia (descodificador MSHV), como «a7 (L)», mesmo com o AP desligado; no descodificador principal só com o multithread desligado, com o AP ligado e fora de Fox/Hound | média: se a estação parou ou mudou de frequência, pode ser um «fantasma» da linha anterior. Para o filtro a priori uma a7 não confirma outra a7. `IK0NHT K1ABC RR73 a7` |
| **a8** | uma lista de mensagens completas entre si e o DX: «IC8TEM K1ABC» sozinho ou com relatório (de −30 a +30), R e relatório, RRR, RR73, 73 ou locator, e «CQ K1ABC FN42» | só FT8, só na sua frequência RX (±5 Hz), com indicativo **e** locator do DX nas caixas, AP ligado, fora de Fox/Hound, e só se nesse período não saiu nenhuma linha a menos de 3 Hz da sua frequência RX | o descodificador escolhe a mensagem da lista mais parecida com o sinal. Serve para fechar um QSO difícil; com o «?» é pouco segura. `IC8TEM K1ABC R-18 a8` |
| **a9** | as outras ajudas do multithread: o CQ do DX que está a seguir, com o respetivo locator («CQ K1ABC FN42»), os RR73 e 73 desse DX para qualquer estação («??? K1ABC RR73»), também com um indicativo composto; as mensagens do seu QSO esperadas perto da sua frequência RX; as ajudas em Hound. Também as linhas da descodificação de banda larga (MSHV) com um tipo de AP de 9 ou mais | FT8, descodificador multithread | a menos segura: verifique-a sempre antes de responder. `W1XYZ K1ABC RR73 a9` |
| **aN d** | como aN (por exemplo «a3 d»): linha recuperada com a deriva e encontrada com essa ajuda a priori | FT8, recuperação da deriva (a partir de 144 MHz), com AP ligado | como a sigla aN; o filtro a priori retém-na como as outras linhas AP. `IC8TEM K1ABC -15 a3 d` |

Em Q65 a sigla começa por **q**:

| Sigla | O que dá como conhecido | Quanto confiar, exemplo |
|---|---|---|
| **q0** | nada: descodificação normal, não a priori | como uma linha sem sigla. `CQ K1ABC FN42 q0` |
| **q1** | «CQ ??? ???» | como a1. `CQ K1ABC FN42 q1` |
| **q2** | «IC8TEM ??? ???» | como a2. `IC8TEM K1ABC FN42 q2` |
| **q3** | «IC8TEM K1ABC ???», ou uma lista de mensagens completas entre si e o DX, como a8 | como a3 ou a8. `IC8TEM K1ABC -21 q3` |
| **q4** | «IC8TEM K1ABC RRR», depois de ter enviado o R e relatório | como a4 (rara) |
| **q5** | a lista de q3, procurando também a deriva do sinal | como a8 (rara) |

O algarismo depois da sigla Q65 conta os períodos somados pela média («q32» = q3 em 2 períodos). O «#» no fim quer dizer que a estação (em modo pile-up Q65) indica que copiou a última transmissão do seu correspondente. O filtro a priori trata q1…q5 como a1…a9; q0 não.

Outros sinais na mesma coluna:

- **?** depois da mensagem, texto cinzento: descodificação AP de baixa qualidade ou sinal no limite em FT8 e FT4 (em FT4 o motor sensível está sempre ligado desde a 1.19.0). Uma a8 recebe-o quando a semelhança com a mensagem escolhida é fraca. Uma a7 nunca o tem.
- **(L)**: a linha vem da fase tardia; pode seguir uma sigla («a7 (L)»). Sozinha não é uma ajuda a priori.
- **d**: linha recuperada com a deriva (veja «Deriva (a partir de 144 MHz)»). Se foi encontrada com uma ajuda a priori, a sigla vem antes do «d» («a3 d», veja a tabela) e o filtro a priori retém-na como as outras linhas AP.

Nos outros modos: o **FT4** tem só a1, a2, a3 e a6 (a3 e a6 só a menos de 50 Hz da sua frequência RX, sem AP em Fox/Hound); o **FST4** tem a1, a2, a3 e a6; o **JT65** com AP tem «aN», com mais um algarismo quando usa a média. Em Hound e nos concursos o conteúdo de a1…a6 muda um pouco (por exemplo a1 = «CQ TEST ???»), e em Hound o multithread marca a9 grande parte das suas descodificações AP.

## Ruído e interferências

- **NB2** (FT8, «com e sem»): uma passagem com o noise blanker e outra sem.
- **AGC −60 dB**: se o rádio não permitir mudar o AGC por CAT, há uma atenuação RX por software ajustável por banda.

# Cores, notificações e filtros

## Cores das linhas

As cores seguem o JTDX: **a cor aplica-se sempre à linha inteira**.

- O **texto** diz o tipo de mensagem: CQ a preto, mensagens para si a vermelho e negrito, linhas do seu DX com outros a cinzento.
- O **fundo** diz o que é novo: DXCC, quadrado, prefixo, indicativo, também «na banda» ou «no grupo de bandas».
- **Já trabalhados**: riscados.
- As cores usam-se em todas as linhas, incluindo relatórios, RRR e RR73.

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
- **Filtros UDP** (desligados por omissão): só os CQ e as mensagens para si vão para o JTAlert, GridTracker e semelhantes, nunca as descodificações incertas. Desde a 1.19.0 as linhas ocultadas pelos outros filtros são enviadas na mesma.
- **Bypass** (cabeçalho da Atividade da banda): mostra tudo por um momento; nunca está ligado ao mesmo tempo que Filtros e CQ/73.
- **Highlight callsigns, grids and countries** (realçar indicativos, quadrados e países), como no JTDX: as linhas que procura em maiúsculas itálicas, na sua cor, sem ocultar nada.
- Quem o chama está sempre a **vermelho** (fundo vermelho, texto preto) em todas as vistas.
- **☰ › Descodificar › Lines to show › Hide partially transmitted messages** (linhas a mostrar › ocultar as mensagens transmitidas em parte; desde a 1.11.0, como no JTDX): se mudar de mensagem nos 2 segundos a seguir ao início da transmissão, a linha da mensagem enviada a meio é substituída pela nova.

# Fazer um QSO

## Duplo clique e primeira mensagem

Um **duplo clique** numa descodificação prepara o QSO. Pode escolher começar com **Tx1** (indicativos e locator) ou diretamente com o **relatório** (Tx2). Com um **clique direito** numa linha escolhe «Chamar com o locator (Tx1)» ou «Chamar com o relatório (Tx2)» só para esse QSO.

Com indicativos compostos ou não padrão o Tx1 é obrigatório. Em Fox/Hound decide o duplo clique; com o Multi Answer ligado, o duplo clique põe a estação na fila.

## Sequência automática

- Funciona como no WSJT-X, mais a regra do JTDX: se a estação chamada não responder e responder uma estação chamada nos últimos 2 minutos, a sequência automática **segue-a** (linhas `W2` no registo). Não vale sob o Multi Answer por slots.
- A TX não arranca se for tarde demais: em FT8 dentro de 4,5 s do início do período, em FT4 dentro de 1,8 s. Para lá disso a mensagem truncada já não poderia ser descodificada.
- O QSO é registado como no WSJT-X. Com o Multi Answer o mesmo indicativo não é registado duas vezes em 10 minutos.
- **Tx CQ**: a frequência do CQ ao lado só se pode escrever com **Tx CQ** ligado. Com um indicativo composto fora da lista curta **Tx CQ** fica cinzento; desde a 1.11.0 fica cinzento logo, também quando fecha as Definições ou muda de subperfil.

## Procurados e DXpeditions

**Acessórios › FT8/FT4 › Listas Procurados (W&P) e DXpedition…**: indicativos, prefixos (com `*`), entidades DXCC e locators. As linhas correspondentes tomam a sua cor. Quando regista um QSO com uma estação procurada, ela sai sozinha da lista.

Fox, Hound, SuperFox e SuperHound escolhem-se em **☰ › Automation › DXpedition (Fox/Hound)** (também em *Descodificar › Modo*); um botão vermelho mostra o estado. Ao sair do FT8, Fox e Hound desligam-se juntamente com Ligar Tx.

# Multi Answer

O **Multi Answer** (do MSHV de LZ2HV) responde a várias estações: uma após outra, ou juntas em **slots simultâneos** como o Fox do WSJT-X. Ligue-o com **Acessórios › FT8/FT4 › Multi Answer** ou **☰ › Automation › Multi Answer**; as opções estão em **Opções do Multi Answer…**. Desde a 1.19.0 está sempre desligado no arranque do NBMODES: é preciso ligá-lo de cada vez.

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

# Hunt W&P+

O **Hunt W&P+** (dos derivados do WSJT-Z) procura estações interessantes e chama-as sozinho. Ligue-o com o botão **Hunt W&P+** do cartão QSO (também em **☰ › Automation**, como **Caça W&P+**); o botão ⚙ abre as opções.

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
- **Descodificadores MSK144** (*Descodificar › Descodificadores MSK144*): **Automático** (por omissão) usa sempre o WSJT-X e o MSHV juntos, também nos PC lentos; também pode escolher WSJT-X + MSHV, só WSJT-X ou só MSHV. Com os dois, as linhas são marcadas **(W)**, **(M)** ou **(WM)** se ambos as encontrarem. Os dB do MSHV são convertidos para a escala do WSJT-X.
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

Desde a 1.11.0 a janela do ecrã MS é um terço mais pequena, com o texto do mesmo tamanho.

## FSK441, JTMS, ISCAT, JT6M, FSK315 e MSKMS

Estes modos usam os **descodificadores e geradores do MSHV** dentro do NBMODES, em receção e em transmissão. O modo escolhe-se no ecrã MS. As linhas vão para a Atividade da banda e para o ALL.TXT com o nome do modo. O descodificador do MSHV já mostra todos os pings.

## Pontos quentes

Nas linhas dos modos MS aparecem os **ângulos dos pontos quentes** A e B (azimute direto ± δ, tabela AMS), como no MSHV.

## Macros como no MSHV

As macros Tx1–Tx7 como no MSHV (também para MSK144, FT8, FT4, Q65 e JT65) estão no separador **Macros Tx** das Definições; **☰ › Ferramentas › MS macros (as MSHV)…** (macros MS como no MSHV) abre-o. As macros por omissão dão as mesmas mensagens de antes.

# EME

- **Q65 Pile-up** (*Descodificar › Q65 Pile-up (DXpedition EME)*): lista de quem chama no cartão Q65, clique = chamar, # = copiou-o, FTOL múltiplo.
- **Janela EME…** (*Acessórios › EME*): tabela de spots VHF+ com azimute e elevação da Lua para si e para o DX, Dgrd e a marca ✓ quando a Lua é visível para ambos. Duplo clique = indicativo DX.
- **Abrir o chat EME (emechat.com)**: abre-se no navegador externo (Edge). Se o Edge ou o WebView2 derem problemas, use **Reparar Edge / WebView2…**.
- **Temperaturas de ruído EME…**: a temperatura de ruído do recetor por banda, usada no cálculo do Dgrd.

# VHF: tropo, aviões, chat e rotor

## Aircraft scatter

**Acessórios › Aircraft scatter**: a partir de 144 MHz, com o locator do DX, o NBMODES lê as posições dos aviões (adsb.fi, OpenSky como reserva) e avisa quando um avião atravessa o volume comum. A janela mostra avião, altitude (FL e metros), início e duração da janela e o Doppler. As opções excluem os aviões abaixo do seu horizonte e os de ângulo de chegada alto demais; pode enviar as janelas ao DX por KST. A janela **☰ › Ferramentas › Aircraft data (exchange with the services)…** (dados dos aviões, trocas com os serviços) mostra cada troca com adsb.fi, VHF e Superiori e OpenSky.

## Chat KST

**Acessórios › Chat & Cluster › Chat KST…**: cliente ON4KST em três painéis (mensagens, estações, escrita), com distância e azimute de cada estação, um ponto de avião (roxo = agora, vermelho = dentro de 3 minutos) e um quadrado verde se a estação estiver confirmada no PSK Reporter. A palavra-passe fica só no cofre de credenciais do Windows. Em 160/80 m usa a sala Low Band.

## DX cluster

**Acessórios › Chat & Cluster › DX cluster…**: janela com filtros de banda e modo; clique = QSY e indicativo DX, duplo clique = chamar. A partir do clique direito numa descodificação pode enviar um spot ao cluster ou ao DXSummit (sempre com confirmação). A janela **Telnet cluster** mostra o texto do servidor.

**Cluster DM4X** (dm4x.ddns.net:8500, spots do PSK Reporter): liga-se sozinho quando o sublinhado do PSK Reporter está ligado, com o seu indicativo e «-7». Quem lhe faz um spot fica logo sublinhado a amarelo, durante 30 minutos; o locator de 6 caracteres declarado por quem faz o spot corrige o CALL3.TXT. A ligação é aguardada até 60 s, e as novas tentativas fazem-se a partir de 60 s.

## Quem me ouve e alerta tropo/Es

- **Acessórios › Janelas › Quem me ouve (PSK Reporter)…**: país, estações, distância, SNR e azimute da última meia hora.
- **Alerta tropo/Es**: se as suas descodificações mostrarem distâncias acima de 800 km em 2 m ou acima de 1500 km em 6 m, o NBMODES avisa com a direção e as estações. Usa só as suas descodificações, sem rede.

## Rotor

**Ferramentas › Rotor (rotctld)…**: com o servidor rotctld do Hamlib, um duplo clique numa descodificação roda a antena para o DX; um aviso indica quando o DX está fora do lóbulo. Para o aircraft scatter há também o PstRotator por UDP (porta 12040).

**☰ › Ferramentas › Station (rotator, power, SWR)…** (estação: rotor, potência, ROE) junta numa só janela o rotor (rodar, parar, apontar ao DX, caminho longo) e o medidor de potência do rádio. Nos modos meteor scatter o rotor pode apontar para os pontos quentes A/B.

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
- **ExtIO** para HDSDR, incluindo a saída I/Q do IC-7610 com a DLL da Icom; a DLL tem de ter a mesma arquitetura do NBMODES (DLL de 64 bits com a versão x64, de 32 bits com a versão x86);
- **RTL-SDR por rede (rtl_tcp)**: endereço e opções no campo «Ficheiro ou DLL», por exemplo `192.168.1.20:1234 gain=30 ppm=-2`; vazio = 127.0.0.1:1234;
- **KiwiSDR** (I/Q ou áudio) pela rede, só receção;
- **SpyServer** (Airspy, HF+, RTL-SDR) pela rede, só receção;
- **SDRangel** pela API REST.

Os SDR que o NBMODES não controla diretamente controlam-se com o SDRangel.

### Escuta dupla

A partir do mesmo fluxo I/Q o NBMODES pode escutar **duas frequências ao mesmo tempo** (por exemplo MSK144 em 144,360 e FSK441 em 144,370), com dois descodificadores e dois ecrãs MS. Continua a haver uma só transmissão, a partir do rádio.

## Escuta de banda larga HF

**Ferramentas › Escuta de banda larga HF (SDR)…** descodifica muitos canais ao mesmo tempo para encontrar onde trabalham as DXpeditions:

- escreva as frequências separadas por vírgulas, também com o modo (`14.074, 14.080 FT4, 14.090 FT8+FT4`), ou use **Preencher** para um canal a cada 2,8 kHz em todo o segmento digital;
- os modos podem ser FT8, FT4, FT2 ou mistos (FT8+FT4, FT8+FT4+FT2);
- o separador **DX ouvidos** destaca os DXCC novos; os spots para o cluster ou o DXSummit pedem sempre confirmação; o PSK Reporter é opcional e está desligado;
- o separador **DX alerts** (alertas DX) tem uma linha por cada DX a chamar, com as bandas e os modos em que é ouvido;
- uma pequena rede neuronal olha para o espectro de cada canal e dá prioridade aos que têm sinal.

**Quantos canais?** Num PC antigo (2 núcleos, 4 GB): no máximo cerca de **8 canais FT8 ou FT4, ou 4 FT2, ou 4 FT8+FT4**. Num PC recente: até 20 canais FT8 ou FT4. Se o PC não acompanhar, a linha de estado diz «N períodos saltados».

# Log e serviços de rede

- **Log ADIF**: como no WSJT-X. «Já trabalhado» lê-se diretamente do log ADIF.
- **QRZ Logbook e Club Log**: *Ficheiro › Log › Envio do log (QRZ, Club Log)*. No fim do QSO é enviado; as credenciais ficam no cofre; se um envio falhar fica numa fila.
- **Opções do JTDX** (desligadas por omissão): distância no comentário do QSO, duplo clique que copia o indicativo, DX Call e Grid vazios à saída.
- **Horário de bandas FT8**: uma tabela de 24 horas UTC com a banda de cada hora; a mudança nunca acontece durante a TX ou um QSO.
- **CALL3.TXT e LoTW**: *Ficheiro › Listas e bases de dados* atualiza o CALL3.TXT e a lista LoTW, também todos os dias, e preenche os locators em falta a partir do G7VRD. O CALL3.TXT instalado com o programa já contém os locators fixos dos logs do IC8TEM (bloco `// [NBMODES-FISSI]`), o vhf.csv e o call3 do JTDX; no primeiro arranque de uma versão nova o seu CALL3.TXT é reescrito uma única vez (o anterior fica em CALL3.bak). As suas entradas manuais ficam acima de tudo. Desde a 1.11.0 o CALL3.TXT é lido numa fração de segundo; os locators aprendidos são gravados no máximo uma vez por hora e ao fechar, e enquanto a lista é relida a barra de estado mostra «Preparing the callsign list…» (a preparar a lista de indicativos…).
- **Locators mudados**: quando uma estação transmite um locator diferente do do CALL3 durante pelo menos 3 períodos em 2 minutos diferentes, o NBMODES atualiza-o. Uma pequena rede aprende com os resultados reais e só pode ficar mais exigente.

# Ferramentas de controlo

## Registo detalhado

Cada versão de teste escreve o registo detalhado `NBMODES-verbose.log` na pasta de dados (`%LOCALAPPDATA%\NBMODES-IC8TEM`), com as horas em **UTC**. Contém as características do PC, cada descodificação, cada escolha da sequência automática, do Multi Answer, do Hunt e da fase tardia, cada opção mudada (antes → depois) e as medidas dos recursos. É a primeira coisa a enviar quando algo corre mal.

As linhas antigas vão para a pasta `verbose-archive`, um ficheiro por dia; desde a 1.11.0 os ficheiros mais antigos do que **Manter no arquivo** (30 dias por omissão) apagam-se sozinhos. O ficheiro atual nunca é apagado.

## Comunicar um problema

**Ajuda › Comunicar um problema…** prepara um zip com o registo detalhado, o ALL.TXT e capturas de ecrã, para enviar ao IC8TEM.

## Quando o NBMODES não responde

Desde a 1.11.0 o NBMODES vigia a sua própria janela. Se ficar parado durante **60 segundos** (mais tempo logo após o arranque, com uma janela de diálogo aberta ou durante operações longas), prepara sozinho o pacote de suporte e guarda-o no **Ambiente de Trabalho** (ou em Documentos), depois abre a janela **«NBMODES is not responding»** (o NBMODES não responde) com o sítio onde pôs o pacote, para enviar ao IC8TEM com algumas palavras sobre o que estava a fazer. Escolha **Wait** (esperar; se o NBMODES recuperar, a janela desaparece sozinha) ou **Fechar** (o NBMODES fecha logo). O NBMODES nunca fecha sozinho.

## Recursos

**Ajuda › Recursos (RAM e CPU)…** mostra RAM e CPU de cada processo em percentagem do PC. Acima de 30 % (média de 60 s) dispara um aviso. As mesmas medidas estão no registo (linhas `RISORSE`) a cada 5 minutos.

## Atualizações automáticas

**Ajuda › Atualizações automáticas…** (só no Windows): o NBMODES consulta o GitHub cerca de 90 segundos depois de **cada arranque** e depois, enquanto estiver aberto, **de 24 em 24 horas**; se o GitHub não responder, tenta de novo ao fim de uma hora. **Verificar agora** funciona sempre. Olha só para as versões oficiais. Descarrega sozinho a versão nova, verifica-a (SHA-256) e pergunta **«Install now?»** (instalar agora?). Com **Install now** o NBMODES fecha e reinicia **logo** com o mesmo rádio, se a estação estiver parada. Se estiver a transmitir, se Ligar Tx estiver ligado ou se houver outra janela aberta, um aviso diz-lhe o que fazer; se não fizer nada, a atualização começa sozinha após 2 minutos com a estação, o rato e o teclado parados; com **Mais tarde** volta a perguntar no arranque seguinte. Antes de instalar guarda uma cópia de segurança e, se algo correr mal, volta à versão anterior. A cópia de segurança (pasta `.nbm-old`) é apagada no primeiro arranque bem-sucedido da versão nova; se a versão nova não arrancar, reinstale a anterior a partir da página de versões (releases). Nunca interrompe uma transmissão. Não é preciso nenhum token do GitHub. A partir da 1.9.0 ou da 1.10.0, instale a versão atual uma vez à mão (ver «Como passar para a 1.11.0»). A opção chama-se **Check, download and verify by itself, then ask before installing** (verificar, descarregar e conferir sozinho, depois perguntar antes de instalar) e está ligada por omissão.

## Ficheiros guardados

«Remover ficheiros guardados após 30 dias» e «Manter os ficheiros WAV guardados» apagam só os ficheiros com os nomes que o programa lhes dá, nunca outros ficheiros da pasta. Desde a 1.19.0 os WAV guardados ocupam no máximo 5 GB, ou o tamanho que escolher em *Ficheiro › Guardar › Espaço máximo para os WAV guardados*.

## Benchmark dos descodificadores FT8

**Ver › Benchmark dos descodificadores FT8…** mostra, para cada período FT8, de onde vem cada descodificação:

| Coluna | Significado |
|---|---|
| Data e hora UTC, banda, MHz, modo | o período |
| Descodificador | *beta8* (descodificador de um fio) ou *multithread* |
| Total | todas as linhas do período |
| b8 passagem 1, 2, 3 e total b8 | as três passagens do descodificador FT8 do WSJT-X 3.3.0-beta8 |
| SD | o descodificador SD do descodificador multithread |
| BP+OSD | o LDPC normal do descodificador multithread |
| FT8S | o descodificador FT8S do descodificador multithread |
| Outras | recuperação da deriva, NB2, a7, a8 |

As passagens beta8 só existem com o descodificador de um fio; SD, BP+OSD e FT8S só com o multithread. Os totais estão no fundo da janela. Os mesmos dados vão para o ficheiro **NBMODES-decoder-benchmark.csv** (ao lado do ALL.TXT, abre-se com o Excel ou o LibreOffice) e para o registo detalhado (linhas `BENCHMARK DECODER`). As descodificações da fase tardia não são contadas aqui: têm as suas próprias linhas `FASE TARDIVA`.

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
| A janela não cabe no ecrã | *Ver › Disposição da janela principal › Automática* e, abaixo de 1600×900, *Ecrã pequeno*; ou a vista compacta ou JTDX |
| As atualizações não chegam (1.9.0 ou 1.10.0) | Instale a 1.19.0 uma vez à mão com o instalador x64 ou x86 do GitHub |
| Um segundo NBMODES não consegue transmitir («só escuta») | Outro NBMODES controla o mesmo rádio: feche-o e reinicie este |
| O rádio não responde, caixa vermelha após 45 s | Desligue o cabo USB do rádio durante alguns segundos (ou desligue e volte a ligar o rádio): o NBMODES volta a ligar-se sozinho |
| O programa fecha ou bloqueia | Se ficar parado 60 s, a janela «NBMODES is not responding» prepara um zip no Ambiente de Trabalho: envie-o ao IC8TEM. Caso contrário, *Ajuda › Comunicar um problema…* e envie o zip |

# Atalhos úteis

| Tecla | Ação |
|---|---|
| F1 | Guia do utilizador do WSJT-X online |
| F2 | Definições |
| F3 | Atalhos de teclado |
| Ctrl+Shift+M | Menu ☰ (todas as vistas) |
| Esc | Parar TX |
| Alt+F1…F6 | Ligar TX e enviar Tx1…Tx6 |
| Ctrl+Shift+P | Vista compacta |

A lista completa está em **Ajuda › Atalhos de teclado** e **Ajuda › Comandos especiais do rato**.

# Agradecimentos

O NBMODES-IC8TEM é software livre (GPL-3.0) de **IC8TEM**, baseado em:

- **WSJT-X** de K1JT, K9AN, G4WJS e a equipa WSJT;
- **JTDX** (cores, filtros, sequência automática, traduções);
- **MSHV** de LZ2HV (Multi Answer, modos meteor scatter, descodificadores FT8/FT4);
- **WSJT-Z** e os seus derivados (Hunt WP+);
- **VU2CPL** (ideias para a base comum);
- **MadModem** de IZ6NNH (recuperação da deriva).

Um agradecimento especial aos **beta testers**:

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Emiliano, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG · Stefano, IK2JUG · Salvo, IT9SVJ · Oreste, IZ8EDJ · Luca, IZ5MMT · I2SVA · Rick, DV6YDG · Carlo, IZ1KGY · Massimo, I5MZY · Felipe, CE3SX · Paolino, IK6BFH · IK4ICZ · Steffen, DD0VF · Davide, IZ8ESX; Francesco, IK0XBX · Andrea, IW0QOX · Mario, IC8AIK

e a todos os radioamadores que experimentam as versões de teste e enviam os seus registos.
