---
title: "NBMODES-IC8TEM — Manual do usuário"
subtitle: "Versão 1.19.0 · janeiro de 2027"
lang: pt-BR
toc-title: "Índice"
---

# O que é o NBMODES

O NBMODES-IC8TEM é um programa para os modos digitais de radioamador. É baseado no **WSJT-X 3.3.0-beta8** (K1JT e a equipe WSJT) e mantém todos seus modos e decodificadores. Acrescenta funções retiradas do **JTDX** e do **MSHV** (LZ2HV) e outras escritas especialmente para VHF, meteor scatter, EME e DX em HF.

O programa foi pensado **também para PC antigos**: bastam Windows 7, 4 GB de RAM e 2 núcleos. Cada função pesada se adapta à potência do PC, e o uso de RAM e CPU se vê em **Ajuda › Recursos (RAM e CPU)…**.

Em resumo, em relação ao WSJT-X você tem:

- uma janela principal redesenhada, com uma coluna de comandos à direita e disposições automáticas para telas pequenas;
- a **fase tardia** FT8/FT4, que relê cada período com outros decodificadores e recupera os sinais mais fracos;
- o **Multi Answer** do MSHV (vários QSO ao mesmo tempo, mensagens compostas) e o **Caça W&P+**;
- os modos meteor scatter do MSHV (FSK441, JTMS, ISCAT, JT6M) e um **tela MS** para os pings;
- chat KST, DX cluster, aircraft scatter, janela EME, rotor, alertas de abertura tropo/Es;
- fontes SDR (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel, KiwiSDR, SpyServer) e **escuta de banda larga** em HF;
- o **filtro a priori**, que retém as decodificações AP duvidosas até serem confirmadas;
- atualizações automáticas com confirmação, um registro detalhado e um botão para relatar problemas.

Este manual também se abre dentro do programa: **Ajuda › Manual do NBMODES…** mostra uma janela com índice clicável, pesquisa (Ctrl+F) e o botão **Abrir o PDF** para o imprimir.

> **Sobre os nomes.** Neste manual os comandos estão escritos como aparecem em português: *Menu › Submenu › Item*. Noutra língua os nomes mudam, mas a posição é a mesma. Desde a 1.11.0 há um único menu, **☰**, em todas as visões (também **Ctrl+Shift+M**): *Arquivo › …* quer dizer *☰ › Arquivo › …*.

# Novidades da 1.19.0

## Decodificação

- **MSK144:** o decodificador do MSHV agora também trabalha em MSK144, junto com o do WSJT-X. E mais: ajuda dos dois indicativos conhecidos (marca «a2»), busca do sinal fraco embaixo do forte e correção de erros mais profunda. Tudo se soma ao que já era decodificado.
- **FSK441:** uma linha «(N)» inteira com os dois indicativos corretos avança o QSO. As linhas sem nada reconhecível ficam em cinza. **Não lidos: N** guarda os últimos 20 pings que não foram lidos: um clique tenta de novo.
- **FT8, mais sinais fracos:** mais passadas na fase tardia, as mais pesadas só nos PCs rápidos. Os sinais no limite ficam em cinza com «?»: não iniciam nenhuma resposta automática e não vão para o PSK Reporter.
- **FT8, dB como no WSJT-X:** os reportes enviados às estações fortes são mais altos do que antes.
- **FT4:** mais uma passada para os sinais fracos e menos trabalho para o PC. O motor sensível está sempre ligado e não há nada para escolher.
- **QO-100 e satélites:** com **Recuperação de drift** ligada, os sinais FT8 que escorregam em frequência são recuperados, a partir de 144 MHz. Desligada por padrão, só para PCs rápidos.
- **Q65:** dá para ver quantos períodos já foram somados na média. Em EME, um aviso chega 10, 3 e 1 minuto antes do fim da janela lunar comum.
- **O quanto uma linha é segura:** deixe o mouse parado sobre uma linha FT8 ou FT4 e a dica diz «segura», «boa» ou «no limite».

## Segurança na transmissão

- **Guardião do PTT** (Windows): um pequeno programa à parte solta o PTT se o NBMODES travar ou for fechado à força.
- **TX sem o operador:** a transmissão é interrompida após os minutos que você escolher. Desligado por padrão, em Configurações › Geral.
- **Decodificador que não reinicia:** o NBMODES continua aberto, interrompe a TX e tenta de novo após 5, 15 e 60 segundos. Em MSK144 você pode continuar transmitindo.
- **Multi Answer** está sempre desligado quando o NBMODES abre.
- **Fechamento durante um QSO:** você pode escolher **Fechar no fim do QSO**.
- **Hound:** os minutos de chamada são definidos nas Configurações.

## Janelas

- **Menu sempre à vista** (IK0NHT, Pierluigi): a caixa que o escondia não existe mais.
- **Estações já trabalhadas riscadas em todas as mensagens** (IZ8EDJ, Oreste), não só em CQ e 73.
- **Aviso «está chamando você»** (IZ0BTV, Simone): com «CQ: None», ele fica na tela enquanto alguém estiver chamando você. Se houver vários avisos, eles se revezam.
- **Dois temas de alto contraste**, preto e branco, e temas escuros mais legíveis.
- **Ctrl e a roda do mouse** mudam o tamanho das decodificações. As linhas alternadas estão no menu Exibir.
- **Escuta dupla** (IK0NHT): «[S]» marca as linhas ouvidas só pelo SDR. A escuta em banda larga agora cobre também 160 e 80 metros.

## Log, rede e arquivos

- **eQSL, QRZ e Club Log:** sem rede, os QSOs esperam e saem sozinhos. **Não enviados**, na janela Log, diz quais faltam e por quê. Depois de uma correção, o NBMODES pergunta se deve enviar o QSO de novo.
- **Senha do eQSL** no chaveiro do sistema, não mais em texto aberto. Se você voltar a uma versão mais antiga, terá de digitá-la de novo.
- **Estados dos EUA por banda:** uma tabela dos estados trabalhados e confirmados, no menu da janela Log.
- **JTAlert e GridTracker** recebem também as linhas ocultadas pelos filtros. Outro programa não pode mais fechar o NBMODES.
- **KiwiSDR:** o que ele ouve não vai mais para o PSK Reporter nem para o LiveCQ.
- **Arquivos WAV salvos:** no máximo 5 GB, ou o tamanho que você escolher. Na primeira vez, um aviso chega três dias antes de qualquer exclusão.
- **Últimos 10 minutos de áudio** para decodificar de novo. Desligado por padrão.
- **Configurações danificadas:** o NBMODES restaura sozinho a cópia de um dia anterior e avisa você.
- **Configurações do WSJT-X** podem ser importadas como perfis completos.

## Mais leve

- Os motores do MSHV reservam 71-78 MB a menos de memória, e o log detalhado é gravado no disco com muito menos frequência.

Essas funções foram testadas em um PC, ainda não no ar. Se você usá-las, conte-nos como foi.

# Novidades da 1.18.0

## QSO e decodificação

- **Multi Answer, TX que ficava desligada** (IZ0BTV, Simone): o NBMODES agora volta sozinho ao CQ, também quando a outra estação não recebe seu RR73 e repete o reporte. O log diz por que a TX desligou. O RR73 é enviado de novo na hora, também com «CQ:» desligado.
- **Multi Answer com vários slots** (IW0QOX, Andrea): as estações que já fecharam o QSO recebem 73, não outro RR73.
- **Locator duvidoso:** em FT8 e FT4 uma marca «⚠» indica um locator longe do país do indicativo. A linha permanece, mas não conta como quadrícula nova.
- **Indicativo e locator sem CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» não aparece mais como Japão; o país é o do indicativo.
- **Clique duplo no 73 de um indicativo composto** (IZ7NLJ): numa linha como «IU5SEY/7 \<E21EIC\> 73» agora E21EIC é chamado. Antes o DX anterior era mantido e recebia o 73.
- **MSK144:** mais uma tentativa nos pings em que a fase do sinal se desloca. Ela se soma ao decodificador anterior sem alterá-lo.
- **FSK441, segundo decodificador (N):** agora ligado por padrão, e ligado uma vez também para quem atualiza. Se você o desligar, ele continua desligado.
- **FT8, menos reportes errados:** sumiram os que o decodificador trazia do período anterior.
- **Aviso Hound:** uma mensagem avisa se o Hound ou o SuperHound está ligado na frequência de chamada normal de FT8.

## Janelas

- **Janelas que se adaptam melhor:** no mesmo tamanho o visual é sempre o mesmo, e os botões encolhem em vez de passar da borda.
- **Os mesmos comandos em todas as visualizações.** Os de um só modo aparecem apenas nesse modo.
- **Contador de QSOs e quadrículas** para o modo em uso.
- **Janela Log ordenada por data e hora** (IC8FAX).
- **Cor em todas as linhas** (IK3BNO, Emiliano): ligada de fábrica, e uma vez também para quem atualiza.
- **Cascata com a escala em cima** (IC8AIK, Mario): opcional, no botão de linhas e hora do espectro.
- **Temas escuros:** o verde de «já trabalhado» é mais escuro e dá para ler o texto.
- **Indicativos entre < > menores** (IZ7NLJ): uma opção do menu Exibir, desligada por padrão. As linhas longas ocupam menos espaço e fica mais fácil ler o país.
- **Lista de frequências** (IZ7NLJ): em Configurações › Geral você escolhe a fonte e o alinhamento. A página Frequências tem três abas internas e os filtros Banda e Modo, e dá para ler até em 1024x768.
- **Visão JTDX** (IZ7NLJ): a barra entre as duas janelas de decodificações pode ser arrastada mais para a direita.

## Rádio e SDR

- **Clique no modo** (IK0NHT, Pierluigi): devolve o rádio ao modo de dados se outro programa o deixou em LSB ou CW.
- **IC-7610 como SDR** (IK0XBX): uma única entrada, «IC-7610 (automático)», encontra sozinha o caminho certo.
- **KiwiSDR e SDR em rede:** cole o endereço da página web; os últimos receptores usados e os favoritos ficam guardados.
- **MAP65 e QMAP com mais receptores:** RTL-SDR, Airspy, HackRF, SoapySDR e HPSDR, também com duas antenas. O Linrad funciona como antes. Eles seguem o rádio mesmo com o SDR na saída de FI dele.
- **Banda larga em abas** (IK0NHT): HF e 50 MHz, VHF com transverter, MAP65 e QMAP, cada um com seus canais.
- **MSKMAP, experimental:** um programa à parte que decodifica MSK144 em toda a largura do SDR. Com um clique duplo em uma estação, o NBMODES vai até lá com o indicativo já preenchido; quem liga a TX é você.
- **Perfis** (DK5EW): o indicativo e o locator já vêm preenchidos, e um botão cria o perfil para outro rádio. **Transformar em perfil para um rádio…** dá rádio e áudio próprios a um perfil que só mudava o indicativo.

## Rede e log

- **LiveCQ de N6NU:** você pode enviar suas decodificações e ler as dos outros. Desligado por padrão.
- **DX cluster** (IC8FAX): fonte à escolha, configurações na mesma janela, spot automático de cada QSO (desligado por padrão).
- **LoTW** (DD0VF, Steffen): uma data final à escolha, e as opções também abrem pelos Filtros.
- **QRZ e Club Log** (IU8MHG, Gianni): os espaços copiados junto com a chave são removidos, e a chave pode ser digitada de novo pelo menu.
- **Importar QSOs do Log4OM e do CQRLOG:** frequência, dia e hora certos. Quem já tinha importado do CQRLOG ou de outro log SQLite deve apagar esses QSOs antes de importar de novo, senão ficam duplicados.
- **Estado dos EUA mais exato:** quando uma quadrícula abrange vários estados, o locator do CALL3 é usado, e o estado vai também para o log. **Completar os estados dos EUA que faltam…**, no menu da janela Log, completa os QSOs antigos: primeiro mostra os números e pergunta.
- **Arquivos WAV salvos** também por apenas **1 dia**: Arquivo › Salvar › Manter os WAV salvos.

## Mais leve

- A gravação de CALL3.TXT a cada hora passa de cerca de 3,5 para 0,3 segundo. O painel de comandos não é mais medido de novo a cada início e fim de TX. Fora de FT8 e FT4 são liberados cerca de 50 MB.

Essas funções foram testadas em um PC, ainda não no ar. Se você usá-las, conte-nos como foi.

# Novidades da 1.11.0

A 1.11.0 coloca ordem na interface (um único menu ☰ em todas as visões, os mesmos comandos em todas as visões, dicas nos menus), traz do JTDX o destaque e uma importação das configurações muito mais completa, torna seguras as atualizações automáticas e a limpeza dos arquivos salvos, e acrescenta o rotor nos pontos quentes, KiwiSDR e SpyServer, e janelas de texto para o cluster e para os aviões. Enquanto uma função nova estiver desligada, decodificações, arquivos e tela ficam como antes.

## Como passar para a 1.11.0 (leia isto primeiro)

- **Se você tem a 1.9.0 ou a 1.10.0, precisa instalar a 1.19.0 uma vez manualmente.** Essas versões não enxergam o novo pacote de atualização (`.nbmpkg2`). Baixe o instalador na página de versões (releases) do NBMODES-IC8TEM no GitHub: **x64** (`NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe`) para Windows de 64 bits, **x86** (`NBMODES-IC8TEM-1.19.0-windows-x86-setup.exe`) para Windows de 32 bits, do mesmo tipo que você já tinha. Instale por cima da versão antiga: as configurações e o log são mantidos.
- **Depois disso, as atualizações são automáticas, com confirmação**: o NBMODES baixa e verifica sozinho a versão nova, depois pergunta **«Install now?»** (instalar agora?) e só instala quando a estação está parada (veja «Atualizações automáticas» no capítulo **Ferramentas de controlo**).
- O novo nome do pacote protege quem usa a versão de 32 bits: antes, corria o risco de pegar o pacote de 64 bits, e o NBMODES deixava de iniciar.

## Um único menu ☰ e dicas nos menus

- **Um único menu em todas as visões.** Nas visões normal e JTDX a barra azul no alto tem só **☰ Menu** (as palavras Arquivo, Exibir, Decodificar… não estão mais lá); nas visões compacta e MSHV há o botão **☰** de sempre. **Ctrl+Shift+M** o abre em todas as visões. No topo fica **Automation** (automação: Multi Answer, Caça W&P+, Wait and Pounce, Responder ao CQ, DXpedition Fox/Hound, Locators e DXCC); abaixo, Arquivo, Exibir, Decodificar, Acessórios, Ferramentas, Perfis e Ajuda, como antes. Os itens de Automation continuam também em Acessórios. Neste manual «Arquivo › …» quer dizer «☰ › Arquivo › …». Os atalhos de teclado são os mesmos.
- **Menu tooltips** (dicas nos menus): se você parar o mouse sobre um item de menu, vê o que ele faz, se ele faz você transmitir e por que está cinza. Elas se desligam em **☰ › Exibir › Menu tooltips** (ligadas por padrão).
- Nas janelas com abas, os nomes das abas não aparecem mais cortados.

## As visões: os mesmos comandos em todo lugar

- **Cada comando é um só em todas as visões**: Auto Seq, Só CQ, F Tol, «Tx CQ» e Fixar freq. Tx (que na visão JTDX se chama **Tx/Rx Split**) funcionam do mesmo jeito em todas as visões, e as cópias ficam cinza quando o comando de verdade está cinza. Se uma visão não mostrar um comando que está ligado, ela avisa: «⚠ Active, not shown here: …» (ativo, não exibido aqui).
- **Perfil, Modo e Banda na barra azul**: o **seletor de perfil** (o botão com o nome do perfil, com «+» para criar um perfil novo) fica na barra azul no alto, logo depois do título e antes de ☰ Menu. Se a barra azul for estreita demais (janelas com menos de cerca de 900 pixels), o seletor dá lugar a um botão com o nome do perfil embaixo; nas visões compacta e MSHV o botão fica na faixa de baixo. As fileiras Modo e Banda podem ser ocultadas com **Exibir › Show the Mode and Band rows** (mostrar as fileiras Modo e Banda) ou com **Configurações › Diversos › Mode and Band rows:** (fileiras Modo e Banda: Automática / Always shown, sempre exibidas / Always hidden, sempre ocultas). Com **Automática** (padrão) elas ficam ocultas quando a janela tem menos de 1100 pixels de largura; quando estão ocultas, aparecem na barra azul as listas suspensas **Modo** e **Banda**, com os mesmos modos e bandas dos botões.
- **Visão normal em janelas pequenas**: abaixo de cerca de 1440×900 a coluna Estado se recolhe em um botão **Estado**; abaixo de 1100 pixels as janelas das decodificações ficam mais largas.
- **Visualização compacta**: com o Multi Answer desligado há a caixa **Commands** (comandos) com os comandos do cartão e, abaixo dos botões, sempre **Vol RX**, **Vol TX** e **Fixar freq. Tx**.
- **Visão JTDX**: o divisor entre as decodificações e a parte direita pode ser arrastado e a posição fica salva; o cartão Fox aparece inteiro em 1024×768.
- **Visão JTDX com três colunas**: nas telas de 15" (1366×768, 1280×720) Atividade da banda, Frequência de RX e comandos ficam lado a lado. **JTDX view, two columns** (visão JTDX, duas colunas) é a segunda opção em **☰ › Exibir › Disposição da janela principal**: decodificações lado a lado em toda a largura e comandos em uma faixa embaixo. Até 1366 pixels o cartão do Multi Answer fica mais compacto.
- **Janela maximizada na primeira inicialização**: na primeira vez a janela principal abre maximizada; depois ela abre de novo como estava quando foi fechada.
- **Visão MSHV**: quando falta espaço, é o espectro que cede primeiro, para que decodificações e comandos fiquem inteiros; ao mudar para MSK144 os comandos não saem mais do lugar.
- **Espectro mais estreito**: nos monitores 4:3 o waterfall desce até 0-3000 Hz em 1024 pixels, o cabeçalho quebra em duas linhas e há a caixa **Scale** (escala), como no JTDX.
- **Espectro de áudio de 0 a 3000 Hz** por padrão: na primeira abertura o espectro mostra 0-3000 Hz e **Início** fica sempre visível no cabeçalho. A **decodificação**, porém, sempre vai pelo menos até 4000 Hz: os sinais acima de 3000 Hz são decodificados mesmo que você não os veja no espectro.
- **Display MS em uma janela separada**, um terço menor, com o texto do mesmo tamanho.
- **Roda só depois de um clique**: Vol RX, Vol TX, AGC e potência só mudam com a roda do mouse depois de um clique no controle deslizante, para você não alterá-los sem querer quando o mouse passa por cima.

Veja o capítulo **A janela principal**.

## Fox, Hound, SuperFox e SuperHound em todas as visões

Submenu **DXpedition (Fox/Hound)** em **☰ › Automation** e em **☰ › Decodificar › Modo**, com uma única escolha marcada (Desligado, Hound, SuperHound, Fox, SuperFox), além de «Hound automático quando um Fox é ouvido» e «Reconhecer SuperFox no FT8 normal»; um botão vermelho mostra o estado. Com Fox ou SuperFox o Multi Answer se desliga e volta com o FT8 normal. Ao sair do FT8, Fox e Hound se desligam sozinhos, junto com Iniciar Tx.

## Filtros, Bypass, destaque e linhas vermelhas

- **Botão Bypass** no cabeçalho da Atividade da banda, em todas as visões: mostra tudo por um momento; nunca fica ligado junto com Filtros e CQ/73.
- **O mesmo bloco de escuta em todas as visões**: Profundidade, NB2, ZAP, AGCc, Filtros, Bypass, CQ/73 e **More…** (mais), com o menu **☰ › Decodificar** organizado nos mesmos grupos (**Signal cleaning**, limpeza do sinal; **Lines to show**, linhas a exibir; **Meteor scatter**). Nenhuma opção foi removida.
- **Highlight callsigns, grids and countries** (destacar indicativos, quadrados e países), como no JTDX: as linhas que você procura aparecem em maiúsculas itálicas, na cor que você escolher, sem ocultar nada. Na visão JTDX as três fileiras «indicativos / quadrados / países» agora destacam em vez de ocultar.
- **Quem chama você fica sempre em vermelho**: fundo vermelho e texto preto, em todas as visões e janelas.
- **Caixas de filtro sem limite de comprimento**, e o nome curto do país também funciona nos filtros DXCC («Germany»).
- O filtro «só CQ/73» também filtra na visão SWL e nas linhas AP confirmadas.

Veja o capítulo **Cores, notificações e filtros**.

## Importação mais completa do JTDX

**☰ › Arquivo › Importar configurações do WSJT-X / JTDX / MSHV…** agora traz do JTDX os dois conjuntos de cores (claro e escuro), os filtros de mensagens, as listas de Procurados, os alertas e o locator de até 8 caracteres; com áudio TCI, liga também o áudio TX via TCI. Traz ainda os países Procurados (também as entidades WAE), os filtros do JTDX que ocultam indicativos ou países (se estavam ligados no JTDX), **Hide partially transmitted messages** (ocultar as mensagens transmitidas pela metade) e o número de passagens FT8. Senhas e tokens nunca são copiados. Veja o capítulo **Instalação e primeira inicialização**.

## Decodificação

- **Indicativos compostos**: uma memória extra no decodificador FT8 multithread, ligada por padrão, encontra mais linhas com indicativos compostos ou «< >».
- **Front end JTDX rc9** e **WSJT-X b8 como complemento**: duas opções experimentais do decodificador FT8, desligadas por padrão.
- **MSK144**: cada ping é decodificado uma vez só, sem linhas duplicadas.
- **Busca do locator** (botão Pesquisar, Ctrl+L, duplo clique) também além de um milhão de linhas do CALL3.TXT: antes, os indicativos depois de OM6KDD não eram encontrados.
- **Decodificação pelo menos até 4000 Hz**: também a fase tardia e o segundo canal SDR, que antes paravam em 3200 Hz.
- **Tx CQ cinza na hora** quando o indicativo passa a ser composto, também ao fechar as Configurações e ao trocar de subperfil; a frequência do CQ só pode ser digitada com **Tx CQ** ligado.
- **Dois NBMODES abertos**: as decodificações da fase tardia não se misturam mais entre as duas cópias.

## Rádio e CAT

- **TX na mesma frequência do DX**: a nova caixa **Allow TX on the same frequency as the DX** (permitir TX na mesma frequência do DX), em *Configurações › Geral*, quadro **Comportamento**, vem **ligada por padrão**, também para quem atualiza. Em FT8 e FT4 não existe mais a parada anti-QRM do WSJT-X: se você chamar o DX na frequência dele e ele responder a outra estação, a TX continua. A parada continua valendo em Fox/Hound, nos concursos, com o Caça W&P+ e com o Multi Answer. Se quiser o comportamento do WSJT-X e do JTDX, desmarque-a. Pedido de IK0NHT.
- **Ligar e desligar o rádio** pelo programa, como no JTDX: **☰ › Ferramentas › Radio power** (alimentação do rádio) e duas caixas em **Configurações › Rádio**.
- **Split «Simular» (Fake It)**: um VFO B que tenha sobrado de outro uso não vira mais a frequência de transmissão; a frequência de transmissão é verificada antes do PTT.
- **Sem CAT**, o programa recomeça a partir da última frequência usada.
- **ALC**: o limite do Vol TX fica fixo e não cai mais com os rádios que enviam o ALC só como 0 ou 100 %.
- **Duplo clique em um spot com Iniciar Tx ligado**: a banda muda e Iniciar Tx se desliga, para que a mensagem antiga não saia na banda nova.
- No Linux a lista suspensa da placa de som é uma lista normal, com barra de rolagem.
- **Rádios em TCI**: se o programa SDR (ExpertSDR, Thetis…) parar de responder com a conexão ainda aberta, ou se o áudio RX parar de chegar, o NBMODES percebe, avisa na barra de status e reconecta sozinho a cada 5 segundos; ele não transmite até a conexão voltar.
- **Um segundo NBMODES no mesmo rádio**: se outro NBMODES já controla o mesmo rádio (mesma porta COM ou mesmo TCI), a segunda cópia inicia **sem CAT, só escuta**: recebe o áudio, não controla o rádio e não transmite. As configurações não mudam.
- **CAT travado no driver**: se o rádio não responder por 45 segundos, um aviso diz o que fazer (desconectar o cabo USB por alguns segundos); o NBMODES reconecta sozinho. O link **Detalhes** no quadro vermelho mostra as últimas mensagens do Hamlib, e o erro do Hamlib é escrito em uma única frase.
- **Cópia travada na inicialização**: se uma cópia do NBMODES ficou travada ao fechar, na inicialização você pode fechá-la e iniciar normalmente.
- **Relógio corrigido sozinho**: se o relógio do PC estiver adiantado ou atrasado, o NBMODES o mede com o servidor NTP (ou, se nenhum servidor responder, com o DT médio das decodificações) e corrige até 3 segundos na recepção e na transmissão, sem mexer no relógio do Windows. Veja «Relógio e período» no capítulo **A janela principal**.

## Log

- Depois de cada QSO registrado, a barra de status diz «QSO com … registrado (banda modo)».
- Frequência RX do log calculada com o áudio RX, e campo da frequência TX na janela de registro do QSO: ideias de PA1HD para o QO-100.
- A janela do log é atualizada depois de cada QSO.

## SDR, escuta em banda larga, cluster e aviões

- **KiwiSDR** (I/Q e áudio) e **SpyServer**: receptores de rede, só recepção.
- Aba **DX alerts** (alertas DX) na escuta em banda larga HF: uma linha para cada DX a chamar, com as bandas e os modos em que ele é ouvido.
- **Escuta dupla SDR + rádio** com contadores corretos e um freio para os receptores distantes.
- **ExtIO da mesma arquitetura do programa**: o NBMODES de 64 bits (x64) carrega DLLs ExtIO de 64 bits, o NBMODES de 32 bits (x86) carrega DLLs ExtIO de 32 bits (quase todas as feitas para o HDSDR). Uma DLL da arquitetura errada gera uma mensagem clara: instale o NBMODES da mesma arquitetura da DLL.
- Janela **Telnet cluster** com o texto do servidor, e janela **Aircraft data** (dados dos aviões) com cada troca com airplanes.live, VHF e Superiori e OpenSky.
- Segundo canal e canais largos em uma thread separada: cerca de um quarto a menos de CPU com quatro canais ou mais.

## O rotor e a janela «Station»

- **☰ › Ferramentas › Station (rotator, power, SWR)…** (estação: rotor, potência, ROE): rotor (girar, parar, apontar para o DX, caminho longo) e medidor de potência do rádio em uma única janela.
- **Rotor nos pontos quentes A/B** nos modos meteor scatter, com o lado escolhido no início do sked.

## Macros como no MSHV

As macros Tx1–Tx7 como no MSHV, também para MSK144, FT8, FT4, Q65 e JT65, ficam na aba **Macros Tx** das Configurações; **☰ › Ferramentas › MS macros (as MSHV)…** (macros MS como no MSHV) abre essa aba. As macros padrão geram as mesmas mensagens de antes.

## Memória em PCs com pouca RAM

- **Waterfall e placa de vídeo**: com algumas placas de vídeo, o waterfall desenhado pela GPU ia ocupando cada vez mais memória. Agora o NBMODES percebe isso, passa o desenho para o processador e avisa na barra de status. Com **☰ › Exibir › Aparência › Desenho do waterfall e do espectro › Automático (GPU se adequada)** ele volta a tentar a GPU depois de 7 dias; com **Sempre com a GPU** fica na GPU.
- **Histórico dos painéis**: nos PCs com 4 GB de RAM ou menos, os painéis das decodificações guardam as últimas 1000 linhas (2000 até a 1.13; na versão de 32 bits com mais de 4 GB são 2000), para que a memória não cresça nas sessões longas.
- **CALL3.TXT mais rápido**: é lido em uma fração de segundo, a fase tardia não guarda uma segunda cópia dele na memória, e o arquivo é salvo no máximo uma vez por hora e ao fechar.

## Fechamento, travamentos e logs

- **Chega de travamentos ao fechar**: o rádio é aguardado por no máximo 10 segundos e o CALL3.TXT é escrito em segundo plano; o NBMODES fecha mesmo que o rádio ou uma conexão não respondam.
- **Aviso de travamento**: se o NBMODES ficar travado por 60 segundos, uma janela «NBMODES is not responding» (o NBMODES não está respondendo) avisa e prepara na Área de Trabalho um arquivo zip de suporte para enviar ao IC8TEM. Você pode escolher **Wait** (aguardar) ou **Fechar**.
- **«Preparing the callsign list…»** (preparando a lista de indicativos…): esta linha aparece na barra de status enquanto o NBMODES relê a lista de indicativos, para que ele não pareça travado.
- **Logs detalhados**: os últimos 30 dias são mantidos, depois são apagados sozinhos.

## Atualizações e arquivos salvos mais seguros

- **Atualizações com confirmação**: só versões oficiais, nenhum token para criar, nunca durante a transmissão, uma única cópia baixada, uma cópia de segurança antes de instalar e volta à versão anterior se algo der errado.
- **Limpeza dos arquivos salvos**: «Remover arquivos salvos após 30 dias» e «Manter os WAV salvos» apagam só os arquivos com os nomes que o próprio programa dá a eles; antes, a primeira opção apagava tudo o que fosse antigo na pasta.
- **Verificação de atualizações no máximo uma vez por dia**: o NBMODES não consulta o GitHub a cada inicialização; **Verificar agora** sempre verifica na hora.
- **Tela inicial**: se você marcou **Do not show this again** (não mostrar de novo), ela volta a aparecer uma vez a cada versão nova; agora a caixa sempre aceita o clique.

## Últimas novidades da 1.11.0

- **Em PCs que não dão conta** (ponto 490): a primeira decodificação vai até 3000 Hz em vez de 4000, depois os ciclos e a sensibilidade são reduzidos; ela volta sozinha a 4000 Hz quando o PC volta a ter folga. Veja «PC lentos: redução de candidatos» no capítulo **Decodificação**.
- **Visão JTDX** (ponto 500): abaixo de **Pesquisar** e **Adicionar** você lê o azimute e a distância do DX (**Az** e **km**; nos modos MS também **HOT** e **El**), como no JTDX. Os botões Tx1–Tx6 podem ser lidos com a janela estreita, e a janela separada **Estado e decodificação** abre ao lado da principal.
- **Visão compacta: «Quem me recebe»** (ponto 503): com o Multi Answer desligado, o cartão dela mostra **Quem me recebe**, as últimas estações que receberam você segundo o PSK Reporter (indicativo, dB, distância, minutos atrás); «recentes/distantes» muda a ordem e ⧉ abre a lista completa, que também está em **Janelas › Estações que me recebem (PSK Reporter)**.
- **Sem destaques vermelho e azul** (ponto 502): os destaques vermelho (indicativo do DX) e azul (locator do DX) herdados do WSJT-X Improved foram retirados em todas as visões; as duas caixas não estão mais nas Configurações.
- **Multi Answer** (ponto 499): uma estação tirada da fila que nunca responde é deixada depois de 3 chamadas; a que já respondeu segue «Tentativas por slot antes de liberá-lo». Se ela chamar de novo, volta para a fila. Se você mudar de banda com o botão do rádio, o Multi Answer e a Caça W&P+ param.
- **FT-847** (ponto 504): marque **Ler e mostrar PWR e ROE** (Configurações › Rádio) e coloque a tecla METER do rádio em PO: em TX o NBMODES mostra a potência como o JTDX (watts indicativos). A potência do FT-847 não pode ser ajustada por CAT: no lugar do controle deslizante **Potência** há o texto «Potência: no rádio».
- **Porta CAT** (ponto 499): se a porta COM do CAT sumir, ele se reconecta sozinho quando ela voltar (a TX fica desligada). O NBMODES corrige um modo do rádio errado (ponto 497). **Testar CAT** em uma cópia só de escuta fica vermelho («Rádio já em uso») (ponto 491).
- **Ajuda e primeira inicialização** (ponto 491): **Ajuda › Mostrar novamente a tela inicial**; na primeira inicialização de uma versão nova aparece uma janela pequena com as novidades e **Abrir o manual**, uma única vez; a segunda tela MS tem as próprias configurações; a importação do JTDX traz também o ligar e desligar do rádio (RigPower); o zip de suporte se chama `NBMODES-support-…zip`.
- **Travado ao transmitir** (ponto 494): se o NBMODES ficar travado por mais de 15 segundos enquanto transmite, ele solta sozinho o PTT e o áudio e desliga o **Iniciar Tx**: a transmissão não recomeça até você ligá-lo de novo.
- **Disco** (ponto 494): os logs detalhados não passam de 200 MB no total; com menos de 500 MB livres no disco, o NBMODES apaga os WAV salvos com mais de um dia (nunca os do último dia).
- **Áudio e suspensão** (ponto 495): áudio parado: aviso aos 5 s e nova tentativa; depois de uma suspensão ele desliga o Iniciar Tx e reconecta rádio e áudio (uma correção do relógio não é uma suspensão); porta UDP já ocupada: uma janela propõe portas novas ou procura outras.
- **Autorreparo** (ponto 496): um decodificador que se fecha reinicia sozinho; um log ADIF travado: arquivo reserva e nova tentativa; janelas fora da tela voltam para a tela. Se o antivírus puser em quarentena o decodificador ou uma das suas DLL, o NBMODES não fecha: um aviso diz que arquivo falta e como recuperá-lo (ou reinstalar), com **Tentar novamente**; enquanto falta, um texto vermelho fixo lembra você e um clique nele abre o aviso de novo.
- **Memória, ALL.TXT, duplicados, .ini** (pontos 497 e 499): a versão de 32 bits com pouca memória libera um pouco e avisa uma única vez; o ALL.TXT é um arquivo por mês; um QSO duplicado é registrado mesmo assim com um aviso; um .ini de configurações danificado é substituído sozinho pela cópia de segurança.
- **Testes (`--test-mode`)** (ponto 492): o NBMODES não baixa nada da internet (CALL3, LoTW, cty.dat, Hamlib, amostras, calendário das DXpedições). Os locators aprendidos vão para `CALL3-in-attesa.txt` e para o CALL3.TXT ao fechar; um CALL3.TXT com blocos duplicados no fim se limpa sozinho sem perder entradas; as entradas manuais, fixas e do cluster não mudam mais com os spots.

### Usando o JTAlert com o NBMODES-IC8TEM

O JTAlert ainda não conhece o NBMODES-IC8TEM pelo nome: ao iniciar, ele procura o WSJT-X (`wsjtx.exe`) e pega a porta UDP das configurações dele. Por isso é preciso iniciar o WSJT-X uma vez, antes do NBMODES.

1. No WSJT-X, Configurações › Reportagem, anote o endereço e a porta do «Servidor UDP» (normalmente `127.0.0.1` e `2237`); deixe ligado «Aceitar pedidos UDP».
2. No NBMODES, na mesma aba: **o mesmo endereço e a mesma porta**, «Aceitar pedidos UDP» ligado e «Identificar-se como WSJT-X via UDP» ligado. Feche o NBMODES.
3. Inicie o WSJT-X e depois o JTAlert; espere até ele se conectar.
4. Feche o WSJT-X; **deixe o JTAlert aberto**.
5. Abra o NBMODES: depois de alguns segundos o JTAlert recebe as decodificações, os alertas e os QSO registrados, e com um duplo clique em um indicativo no JTAlert você responde a ele no NBMODES.

Nunca use o WSJT-X e o NBMODES ao mesmo tempo na mesma porta UDP nem com o mesmo rádio. A porta precisa ser a mesma nos dois e o JTAlert só a lê ao iniciar: se você mudá-la, feche tudo e comece de novo. Se reiniciar o JTAlert, repita os passos 3-5. Deixe ligado «Identificar-se como WSJT-X via UDP». Com `--rig-name`, use o mesmo nome nos dois. O JTAlert 2.100 e posteriores não funcionam no Windows 7 nem no 8.

## Agradecimentos desta versão

Agradecemos aos autores das ideias dos filtros **NB2** (NR0V, LZ2HV, DL2FW) e **ZAP** (K1JT e o WSJT Development Group), a PA1HD pelas ideias para o QO-100 e aos testers que experimentaram esta versão: IK0LYL, IZ1DNQ, IU1MJS, IW1ACL, IV3DXW, IK3BNO, IZ0BTV, IK5AEQ, IK3JLT, IC8FAX, IZ7AUH, IT9RWB, IW1DQS, IZ0JNY e aos demais. Os testers também estão no capítulo **Agradecimentos**.

# Novidades da 1.5.0

- **Visão MSHV** (*Exibir › Disposição da janela principal › Visão MSHV*): uma única janela como no MSHV, com o display MS dentro dela (período atual e anterior, Tom/Contraste, 2D/1D, D1/D2, Velocidade, Início e Banda, Salvar 1/Salvar 2, ZAP, NB2), Atividade da banda e Frequência de RX lado a lado. Pelo mesmo menu se volta à visão normal ou compacta.
- **Icom LAN**: novo rádio «Icom LAN» em *Configurações › Rádio*: CAT, PTT e áudio a 48 kHz pelo cabo de rede, sem placa de som nem cabo USB; usuário e senha no chaveiro do sistema, modelo reconhecido automaticamente. *Ainda não testado com um rádio real.*
- **Uma única janela de Filtros**: a aba Filtros do WSJT-X passa a fazer parte da janela Filtros do NBMODES; as palavras-chave e os indicativos a ocultar ficam em um só campo.
- **Meteor scatter**: o «Gráfico rápido» agora é *Exibir › Display de meteor scatter*; o display não amplia mais o ping selecionado, tem um controle deslizante «Nível da linha branca» (±20 dB) e não tem mais o painel «Decodificações dos pings». Em MSK144/FSK441 o botão TX mostra «TX 1st/odd» / «TX 2nd/even». A decodificação de um clique no display roda à parte e não trava mais a janela.
- **MSK144**: cada ping vai na hora para os decodificadores do WSJT-X e do MSHV e aparece na hora na Atividade da banda; nos modos meteor scatter nenhum filtro remove linhas; «Automático» usa sempre os dois decodificadores.
- **Novo chat KST**: sala em lista suspensa, filtros por distância, «Para mim», «Só QRV neste modo», «Ocultar trabalhados»; mensagens em uma tabela compacta e botões para indicativo DX, Sked?, QRV aqui, rotor, aircraft scatter.
- **Decodificações como no JTDX 2.2.160**: cores padrão tiradas do JTDX; nas linhas CQ/73 o fundo vai até o ponto; nas linhas coloridas o texto é preto em fundos claros e branco em fundos escuros, também depois de trocar de tema. Quando um período não mostra nenhuma linha, a sua linha cinza não fica: ela é substituída pela do período seguinte.
- **Menus**: «FT8 Activity» sem o dia; «Compensação AGC FT8» logo abaixo de «Reduzir decodificações falsas»; os dois benchmarks em *Ferramentas › Testes e comparações*; nomes dos temas traduzidos.
- **Registro detalhado**: o arquivo guarda só o último dia, o resto vai para o arquivo morto (*Arquivo › Log detalhado*).
- **EME e banco de testes**: Doppler comparado com o MSHV-IC8TEM e com um cálculo independente (o NBMODES está certo até 10 GHz); Q65-60D e Echo testados com sinais simulados; comparação LDPC(128,90) versus LDPC(174,91) em `docs/LDPC-128-90-vs-174-91.md`.
- **Linux**: resta apenas o pacote x86_64.

# Novidades da 1.4.1 e da 1.4.2

- **Decodificações no estilo do JTDX**: o DT positivo e o negativo ficam na mesma coluna; o caractere com o ponto LoTW vem logo depois da linha cinza do período; depois o país e a marca a priori (a1…a9, (L)). Uma novidade (DXCC, quadrado, prefixo, indicativo) colore o fundo de toda a linha, em negrito.
- **Vista compacta**: frequência, relógio e «TX 00/30» só na faixa de cima; os seis botões grandes em uma grade 2×3; Tx1–Tx6 estreitos com Vol RX, AGC, Vol TX e nível em coluna à sua direita; um botão **Filtros** ao lado de «TX 00/30» (clique = filtros ligados/desligados, verde = ligados; clique direito = janela dos filtros).
- **Visão normal**: quando não há espaço ao lado dos botões grandes, os volumes vão em coluna à direita de Tx1–Tx6. Botões grandes menores (10 pt) e margens laterais mais estreitas.
- **Tema «Malva»** em *Exibir › Tema*.
- **FT8 como no JTDX 2.2.160**: compensação do AGC (*Decodificar › Compensação AGC FT8*, desligada por padrão: ligue-a só com o AGC do rádio ligado) e DT center automático.
- **Multi Answer**: com mais RR73 do que slots, só são registrados os QSO cujo RR73 vai realmente para o ar.
- **CALL3.TXT**: um só arquivo com 1.324.009 indicativos (fontes baixadas, locators fixos dos logs do IC8TEM, vhf.csv, call3 do JTDX) e o cluster **DM4X**, que corrige os locators declarados pelas estações.
- **FT8 Activity**: dia e horário em UTC, extrato ADIF para enviar no fim da noite ou ao fechar, locator a partir da comparação de várias fontes (veja o capítulo FT8 Activity).
- **Escuta em banda larga**: o campo Frequências aceita também «7.074.000», «14074 kHz», «28.074FT4» e diz o que não entendeu.
- **EME**: Tx Shift até ±999,999 MHz em passos de 1 kHz, com a frequência de TX real.
- **Linux**: pacotes para Arch Linux ARM (aarch64) e Arch/Manjaro/EndeavourOS (x86_64), instalador (`sudo pacman -U …`) ou arquivo compactado para usar sem instalar (`./nbmodes.sh`).

# Instalação e primeira inicialização

## Instalar

1. Execute o instalador `NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe` (Windows de 64 bits) ou `…-windows-x86-setup.exe` (Windows de 32 bits) e siga os passos. O NBMODES se instala ao lado do WSJT-X e do JTDX sem lhes tocar: pastas, configurações e logs ficam separados. Se você tem a 1.9.0 ou a 1.10.0, leia «Como passar para a 1.11.0».
2. O instalador não contém a API do SDRplay nem a DLL da Icom para ExtIO: se precisar delas, baixe-as dos sites dos fabricantes.
3. Na primeira inicialização corre o **teste de aceitação automático**: verifica áudio, CAT, o decodificador com arquivos WAV de teste, pastas e rede, e escreve o resultado no registro detalhado (linhas `COLLAUDO`). Nunca transmite.

## A tela inicial e a janela principal na primeira inicialização

Enquanto o NBMODES inicia, aparece a **tela inicial**. Se você marcar **Do not show this again** (não mostrar de novo), não a vê mais, mas desde a 1.11.0 ela volta a aparecer **uma vez a cada versão nova**. Na primeira inicialização a janela principal abre **maximizada**; depois ela abre de novo como estava quando foi fechada.

## Primeira inicialização guiada

Na primeira inicialização uma janela propõe, passo a passo:

- **importar as configurações** do WSJT-X, JTDX ou MSHV (**Arquivo › Importar configurações do WSJT-X / JTDX / MSHV…**). Os arquivos dos outros programas são só lidos: vê uma pré-visualização e as configurações se aplicam quando clica em OK. Do JTDX traz também as cores (claro e escuro), os filtros de mensagens, as listas de Procurados, os alertas e o locator de até 8 caracteres, os países Procurados (também as entidades WAE, como IT9 Sicília), os filtros do JTDX que ocultam indicativos ou países (só se estavam ligados no JTDX: os indicativos vão para a Ignore List, os países para os filtros DXCC), **Hide partially transmitted messages** (ocultar as mensagens transmitidas pela metade) e o número de passagens FT8; senhas e tokens nunca são copiados;
- **importar o log** do QLog, Log4OM, CQRLOG ou de um arquivo ADIF (**Arquivo › Log › Importar QSOs**). O log original nunca é alterado;
- verificar **indicativo, locator e placa de som**. Se faltar a placa de som, um aviso avisa na hora.

Para refazer tudo desde o início use **Arquivo › Reconfiguração guiada…**, que percorre os mesmos passos.

## Perfis de estação

Se você usa vários rádios ou estações, cada configuração do WSJT-X é um **perfil**. O menu **☰ › Perfis** os lista: o ativo está assinalado e os outros se ativam com um clique (rádio, áudio e todas as configurações do perfil mudam juntos).

Os **subperfis por indicativo** são outra coisa: mudam só o indicativo e o locator (por exemplo IC8TEM em casa e IC8TEM/P em portátil), e as decodificações ficam. Nas visões normal e JTDX você os escolhe no **seletor de perfil** da barra azul no alto, logo depois do título: o menu dele lista os perfis (a marca fica no ativo) com **New profile…** (novo perfil), **Edit this profile…** (editar este perfil) e **Delete this profile…** (excluir este perfil), e o **«+»** ao lado cria um novo. Se a barra azul for estreita demais (janela com menos de cerca de 900 pixels), o seletor dá lugar a um botão com o nome do perfil embaixo; nas visões compacta e MSHV o botão fica na faixa de baixo. A troca é recusada enquanto você transmite ou tem um QSO pela metade.

# A janela principal

## As zonas da janela

- **Atividade da banda** (à esquerda): todas as decodificações do período.
- **Frequência de RX**: as linhas da sua frequência de recepção e do QSO em curso.
- **Cartão de comandos**: mensagens Tx1–Tx6, frequência, relógio, botões grandes (Iniciar Tx, Interromper Tx, Monitorar, Sintonizar), volumes RX e TX.
- **Coluna da direita**: os cartões recolhíveis **Estado**, **Filas e listas**, **Decodificar**, FT8 Activity e Filtros. Arraste a faixa da margem para a alargar ou estreitar; duplo clique para voltar à largura automática.
- **Botões de modos e bandas**: em cima ou à direita em coluna (**Exibir › Bandas e modos à direita**). Com **Exibir › Botões de modos e bandas…** escolhe que botões mostrar. Se as fileiras não couberem, ou com **Exibir › Show the Mode and Band rows** (mostrar as fileiras Modo e Banda) desligado, **Modo** e **Banda** viram listas suspensas na barra azul no alto (*Configurações › Diversos › Mode and Band rows:*, fileiras Modo e Banda: Automática / Always shown, sempre exibidas / Always hidden, sempre ocultas; Automática oculta as fileiras quando a janela tem menos de 1100 pixels de largura).
- **Espectro**: por padrão mostra 0-3000 Hz; a decodificação continua indo pelo menos até 4000 Hz (também a fase tardia e o segundo canal SDR; o limite inferior segue **Início**).

## Disposição automática e telas pequenas

**Exibir › Disposição da janela principal** oferece três opções:

- **Automática**: o NBMODES escolhe a disposição segundo a largura e a altura da janela;
- **Atividade da banda em toda a altura**: decodificações à esquerda em toda a altura, comandos à direita;
- **Clássica**: a disposição do WSJT-X.

No mesmo menu, na parte das visões, você escolhe a visão: **Visão normal**, **Visualização compacta**, **Visão MSHV** ou **Visão JTDX**. Desde a 1.11.0 os comandos são os mesmos em todas as visões; um comando que está ligado mas que a visão não mostra aparece na lista «⚠ Active, not shown here: …» (ativo, não exibido aqui).

A **Visão JTDX** é como no JTDX: Atividade da banda à esquerda em toda a altura, os comandos acima e abaixo da Frequência de RX, com botões estreitos. Desde a 1.12.0 não existem mais as formas de três e de duas colunas.

Se a disposição escolhida não couber na janela, o NBMODES usa a mais próxima que cabe e o escreve no registro (linha «Disposizione finestra»).

### Vista compacta (dois NBMODES lado a lado)

**Exibir › Vista compacta** (Ctrl+Shift+P) serve para ter dois NBMODES um ao lado do outro num tela de 1920×1080, por exemplo um por rádio. Em vez da barra de menus e dos botões há uma só linha:

- **☰** abre o menu, o mesmo de todas as visões (também com Ctrl+Shift+M), com **Automation** (automação) no topo;
- o **nome da instância** (o dado com `-r`, por exemplo `nbmodes.exe -r "IC-9700"`) nsua cor; a cor é também a margem superior da linha e se muda com **Exibir › Cor da instância…**;
- as listas pendentes **Banda** e **Modo**, depois frequência, hora UTC, período TX, nível de áudio e estado do CAT.

A Atividade da banda ocupa toda a altura à esquerda; à direita ficam Frequência de RX, o cartão de comandos e por baixo **Multi Answer** (desligado: um cartão pequeno com **Ligar**); com o Multi Answer desligado há a caixa **Commands** (comandos) com os comandos do cartão e, abaixo dos botões, sempre **Vol RX**, **Vol TX** e **Fixar freq. Tx**. Os cartões Estado, Filas e listas e Decodificar, a legenda e os botões desaparecem. Em WSPR a coluna dos cartões fica. Pressione de novo em Ctrl+Shift+P para voltar à janela completa.

Em telas menores que 1600×900, **Configurações › Geral › Tela** tem o item **Tela pequena**: botões e campos mais finos e o tipo de letra MS Shell Dlg 2 a 8 pontos. Com **Automática** decide o programa no inicialização.

## Cartão Estado

O cartão **Estado** mostra numa grelha: rádio e CAT, TX, potência e ROE, atividade em curso, última transmissão, Doppler, rede, áudio, uso de RAM e CPU. Se o rádio não responder, se o áudio faltar mais de 10 segundos ou se o CAT perder respostas, o aviso aparece aqui e não numa janela pop-up.

## Relógio e período

- O grande **relógio UTC** mostra a hora do PC. A diferença em relação ao servidor NTP («NTP +0.03 s», por padrão `pool.ntp.org`, muda-se com o botão direito) aparece na faixa embaixo à direita e fica vermelha acima de ±0,5 s.
- **Correção automática do relógio** (desde a 1.11.0): o NBMODES mede o relógio com o servidor NTP (ou, se nenhum servidor responder há mais de 30 minutos, com o DT médio das decodificações FT8/FT4) e **o corrige sozinho** em até ±3 s, um passo por período, nunca enquanto você transmite ou sintoniza. Ele desloca só os seus próprios períodos (recepção, transmissão, hora UTC das decodificações); o relógio do Windows não é alterado. A correção não é salva. Uma pequena janela no alto à direita da janela principal avisa sem travar nada, por exemplo «⚠ Relógio adiantado 0.72 s (NTP)», com os botões **Correct … s** (corrigir … s) e **Remove correction** (remover a correção) e a caixa **Corrigir automaticamente**. Se o relógio estiver errado em mais de 3 s, ele pede para você acertar a hora do Windows (*Configurações › Data e hora › Sincronizar agora*).
- **Clique direito na diferença NTP** na faixa de baixo: **Corrigir automaticamente** (ligado por padrão; desligado, o NBMODES só avisa), **Remove correction (… s)** (remover a correção) e **Servidor NTP...** para escolher outro servidor.
- A **barra do período** é verde no seu período, cinza em recepção e vermelha em transmissão.
- A caixa **TX 15/45** (ou 00/30) diz em que metade do minuto transmite.

## Frequência: cliques e roda

Sobre a frequência (QRG) pode:

- **clicar com o botão esquerdo num algarismo** para o baixar e **com o direito** para o subir, como no JTDX;
- usar a **roda** do mouse sem clicar: sobre um algarismo muda esse algarismo, noutro sítio move ±1 kHz. A frequência vai para o rádio 150 ms depois do último passo. Em transmissão a roda não faz nada.

# Configurações

Abra-as com **Arquivo › Configurações...** ou **F2**. Se as abrir em recepção, a abertura espera pelo fim do período: não perde decodificações. Em telas pequenas a janela fica dentro da tela e cada página desliza.

> **A roda sobre os campos.** Uma caixa numérica ou uma lista pendente muda de valor com a roda **só depois de um clique no campo**. Sem clique, a roda desliza a página: nada muda por engano.

## Rádio (CAT)

- Escolha rádio, porta e velocidade como no WSJT-X. Para os rádios SDR há o **TCI** (ExpertSDR, SunSDR e compatíveis), com áudio RX e TX por TCI sem reiniciar.
- **Pesquisa do CAT**: se não souber que configurações usar, a pesquisa automática experimenta porta, velocidade, controlo de fluxo e RTS. Nunca transmite. Também inicia da janela de erro do rádio.
- **Split**: «Rádio» ou «Simular» (Fake It). Se o ExpertSDR voltar a ligar o split sozinho, o NBMODES o desliga de novo.
- **Radio power** (alimentação do rádio): **☰ › Ferramentas › Radio power** liga e desliga o rádio, como no JTDX (duas caixas em *Configurações › Rádio*).
- Com o split **«Simular»** (Fake It), um VFO B que tenha sobrado de outro uso não é mais tomado como frequência de transmissão.
- **Desvios dos transverters**: em **Configurações › Frequências**, para cada banda, com desvios RX e TX separados (coluna *Offset TX*; vazia = como RX).
- Se uma banda for **recusada pelo rádio** (por exemplo 144 MHz num equipemento só HF), aparece logo um aviso e a frequência continua editável.
- **Erros isolados do CI-V** (IC-7300 e semelhantes): o Hamlib tenta três vezes antes de fechar o controlo. Conselho: *CI-V Transceive* desligado e nenhum outro programa na mesma porta CI-V.
- **Rádio que não responde** (desde a 1.11.0): o quadro vermelho «Erro no Controle do Rádio» tem os links **Configurações**, **Encontrar configurações CAT…** e **Detalhes** (as últimas mensagens do Hamlib). Se o rádio não responder por 45 segundos (a conexão está travada dentro do driver da porta dele), um aviso pede para você desconectar o cabo USB do rádio por alguns segundos (ou desligar e ligar o rádio); o NBMODES reconecta sozinho a cada 5 s, depois do primeiro minuto a cada 30 s, e a transmissão fica desligada até você ligá-la de novo.
- **TCI** (desde a 1.11.0): se o programa SDR parar de responder com a conexão ainda aberta, o NBMODES pede de novo o áudio RX depois de 10 segundos e, depois de 20 segundos sem sinais de vida, fecha a conexão e reconecta sozinho a cada 5 segundos, nunca enquanto você transmite. O quadro «TCI connection lost» (conexão TCI perdida) avisa; nada é transmitido até a conexão voltar.
- **Fechamento e cópia travada**: ao fechar, o NBMODES aguarda o rádio por no máximo 10 segundos. Se na próxima inicialização uma cópia anterior ainda estiver travada, o botão **Close the stuck copy and start normally** (fechar a cópia travada e iniciar normalmente) a fecha.

### Vários programas no mesmo rádio

O NBMODES oferece um **servidor rigctld** (127.0.0.1:4532) e um **servidor TCI** (ws://127.0.0.1:41001) para outros programas: **Ferramentas › Servidores para outros programas**. É melhor do que um repartidor de portas: se o NBMODES vir nsua porta CAT respostas destinadas a outro programa, o indica no cartão Estado («CAT: faltam respostas»).

**Dois NBMODES no mesmo rádio: só escuta** (desde a 1.11.0). Se você abrir um segundo NBMODES com o mesmo rádio (mesma porta COM, ou mesmo endereço, porta e receptor TCI), aparece o quadro «Radio already in use» (rádio já em uso) e a segunda cópia inicia **sem CAT, só escuta**: recebe o áudio (com áudio TCI nem isso), não controla o rádio e não transmite; Iniciar Tx, Sintonizar e CQ ficam cinza. Suas configurações não mudam: para controlar o rádio por ali, feche o outro NBMODES e reinicie este. Não vale para rigctld, Omni-Rig, DX Lab, HRD e FLRig, que já compartilham o rádio; RX1 e RX2 do mesmo rádio TCI não se bloqueiam.

## Áudio

Como no WSJT-X. Além disso, o cartão Estado tem um indicador do nível de entrada e avisa se o áudio faltar. Os volumes **Vol RX** e **Vol TX** estão na fila dos botões grandes; o valor em dB pode ser digitado à mão. **Vol RX**, **Vol TX**, AGC e potência só mudam com a roda do mouse depois de um clique no controle deslizante.

## Geral: sequência automática

- **Watchdog de TX**: minutos de transmissão sem intervenção após os quais a TX para. O mesmo valor está também na janela principal.
- **Repetições sem resposta** e **depois CQ**: após quantas transmissões da mesma mensagem sem resposta a sequência automática desiste (4 por padrão, 0 = nunca). Com *depois CQ* desligado (padrão) a transmissão para (Iniciar Tx desligado, o indicativo DX permanece); com *depois CQ* ligado o DX é apagado e o programa volta ao CQ. Vale com *Auto Seq* ligado, não com Multi Answer, Fox/Hound e concursos.
- **MS: desistir após**: nos QSO aleatórios em meteor scatter (MSK144, FSK441, JTMS, ISCAT, JT6M), com Auto ligado, após quantos minutos sem um ping da estação chamada o programa volta ao CQ (10 por padrão, 0 = nunca).
- **Allow TX on the same frequency as the DX** (permitir TX na mesma frequência do DX; quadro **Comportamento**, ligada por padrão): em FT8/FT4, se você chamar o DX na frequência dele e ele responder a outra estação, a TX continua. Desligada: a TX para, como no WSJT-X e no JTDX. Fox/Hound, concursos, Caça W&P+ e Multi Answer mantêm a parada.
- **Filtragem do log** (sob os dados da estação): «Usar o indicativo atual» e «Filtrar o log a partir da data/hora». Garantem que só os QSO certos contam como «já trabalhados».

## Log e LoTW

Usuários LoTW: um indicativo conta como usuário LoTW se enviou há menos de N dias **ou** depois de uma data escolhida. A marca LoTW no fim da linha se liga em **Exibir › Aparência**.

# Decodificação

## FT8 e FT4 em três tempos

O NBMODES decodifica cada período FT8 em três momentos:

1. **decodificações antecipadas** por volta de 11,8 e 13,5 s, para ver logo os sinais fortes;
2. **decodificação final** por volta de 14,7 s, a que guia a sequência automática;
3. **fase tardia** (*Decodificar › Fase tardia FT8/FT4*): durante o período seguinte, num processo separado, o mesmo áudio é relido pelo decodificador beta8 e pelo MSHV. As linhas encontradas assim têm **(L)** na coluna das anotações e passam por um filtro contra falsas decodificações (formato, ALLCALL7/CALL3, indicativos ouvidos na última hora).

A fase tardia é **automática**: desse liga se a decodificação final chegar atrasada ou o PC estiver no limite, e volta a se ligar quando tudo regressa a tempo. As linhas `FASE TARDIVA` do registro dizem o que fez. Nos testes deu cerca de 4 % mais linhas em FT8.

As linhas tardias podem ser clicadas como as outras. Se uma linha tardia for uma resposta para você e chegar **dentro de 3 segundos** do início do período (1,8 s em FT4), o Multi Answer responde logo neste período.

## PC lentos: redução de candidatos

Se a decodificação não acompanhar, o NBMODES a alivia por degraus (**Decodificar › Potência do PC**):

1. primeiro reduz os candidatos FT8 a 60 %, 40 % e 25 %, sem perder linhas;
2. depois baixa sensibilidade e ciclos, só se ainda for preciso.

Com **Redução de candidatos (FT8): Automática** faz tudo sozinho; também a pode fixar ou desligar. As linhas `NBM decode load level` do registro dizem em que degrau está.

## Deriva (a partir de 144 MHz)

Em VHF e acima, quando o DX (ou um sinal perto da sua frequência RX) não é decodificado, o NBMODES procura uma **deriva linear** até ±5 Hz/s (ajustável de ±2 a ±6 no separador Decodificar), a corrige e tenta de novo. As linhas recuperadas assim terminam em **d**. Método MadModem de IZ6NNH.

## Decodificações a priori (AP) e filtro a priori

As decodificações a priori (marcadas a1…a9, q1…q3) são as mais fracas mas também as mais sujeitas a erro. O **filtro a priori** (**Exibir › Benchmark a priori**):

- retém as decodificações AP mais fracas do que o limiar (por padrão −22 dB) e as escreve só no ALL.TXT;
- as mostra com a marca **[PSK]** quando o emissor está ativo no PSK Reporter nos últimos 5 minutos, ou **[BIS]** quando a mesma mensagem volta num período posterior;
- **mostra sempre logo** as mensagens para você da estação com quem está em QSO.

A partir de 50 MHz o filtro está desligado por padrão (caixa «Também a partir de 50 MHz»). A janela do benchmark mostra estatísticas e permite mostrar à mão as linhas retidas (marca **[MAN]**, nunca passada à sequência automática) ou confiar num emissor durante a sessão.

### Como funciona, passo a passo

Uma mensagem FT8 ou FT4 tem 77 bits: 29 para o primeiro indicativo, 29 para o segundo e 19 para o resto (reporte, locator, RR73 e tipo de mensagem). Quem transmite acrescenta 14 bits de verificação e 83 de correção: 174 no total. O decodificador trabalha assim:

1. Primeiro tenta sem ajuda. Se conseguir, a linha sai sem sigla.
2. Se não conseguir, supõe uma parte da mensagem, por exemplo os dois indicativos, como se a tivesse recebido perfeitamente, e procura só o resto.
3. Verifica o resultado: precisa concordar com o sinal e com os 14 bits de verificação. Se não, não sai nada. A verificação pode errar: por acaso passa uma tentativa em 16.384, e as tentativas são muitas. É daí que vêm as linhas falsas.
4. Se a verificação passar, a linha sai com a sigla da ajuda usada.

| AP | Bits supostos | Bits a ler |
|---|---|---|
| **a1**, **a2** | 32 | 45 |
| **a3** | 61 | 16 |
| **a4**, **a5**, **a6** | 77 | nenhum: só verifica se essa mensagem está lá |

Segundo os autores do WSJT-X, o AP faz ganhar até 4 dB, com algumas decodificações falsas a mais. **a7** e **a8** trabalham de outro jeito: comparam o sinal com uma lista de mensagens completas e ficam com a mais parecida.

### Quais ajudas ele tenta em cada momento do QSO

Depende da mensagem escolhida (Tx1…Tx6), porque é por ela que o decodificador sabe qual resposta esperar:

| Mensagem escolhida | FT8, multithread | FT8, WSJT-X | FT4 |
|---|---|---|---|
| Tx6 (CQ) | a1, a2, a3 | a1, a2 | a1, a2 |
| Tx1, Tx2 | a1, a3 | a2, a3 | a2, a3 |
| Tx3 | a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx4 | a2, a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx5 (73) | a1, a2 | a1, a2, a3 | a1, a2, a3 |

a3, a4, a5 e a6 precisam do indicativo do DX no campo dele. a7, a8 e a9 têm regras próprias, na tabela das siglas.

### Quando o AP não pode ajudar

- **Campo do DX vazio ou errado.** Vazio: a3…a6 não são tentados. Errado: o decodificador procura a estação errada, e uma linha falsa traria justamente esse indicativo. Limpe o campo no fim do QSO.
- **Longe da sua frequência.** a3…a6 só são procurados perto da sua frequência RX (em FT8 também TX): se o DX mudou, mude também.
- **Ativar AP desligado**, ou indicativos compostos: com o decodificador do WSJT-X algumas ajudas não são tentadas.

### Como avaliar uma linha AP

Olhe para a parte **lida**, não para a suposta: em «IC8TEM K1ABC R-15 a3» o decodificador só leu «R-15». Confie se a estação já estava ali, com frequência e DT parecidos, e se a mensagem é a que você espera nesse ponto do QSO. Duvide de um indicativo nunca ouvido, de um locator que não combina com o país ou de um DT estranho. Na dúvida, espere mais um período: uma mensagem verdadeira costuma se repetir, uma falsa quase nunca.

### O que significa cada sigla

A sigla diz **o que o decodificador deu como conhecido**: essa parte da mensagem ele não leu do sinal, ele supôs. O resto (os «???») ele leu de verdade. Quanto mais partes são dadas como conhecidas, mais sinais fracos aparecem, mas mais fácil é a linha estar errada.

No FT8 trabalham dois decodificadores: o **multithread** (padrão, vem do JTDX) e o do **WSJT-X** (com o multithread desligado). Eles procuram as mesmas coisas, com algumas diferenças escritas na tabela. Nos exemplos você é IC8TEM e na caixa DX Call está K1ABC (locator FN42).

| Sigla | O que dá como conhecido | Quando aparece | Quanto confiar, exemplo |
|---|---|---|---|
| **a1** | «CQ ??? ???»: só que é um CQ (nos concursos «CQ TEST», «CQ FD», «CQ RU», «CQ WW») | quando você chama CQ ou não está em QSO, e depois do seu 73; com o multithread também quando você chama um DX ou envia o relatório para ele | bastante: indicativo e locator são lidos do sinal; confira um indicativo que você nunca ouviu. `CQ K1ABC FN42 a1` |
| **a2** | «IC8TEM ??? ???»: o seu indicativo no início | com o multithread só nos 2 minutos depois de uma transmissão sua; com o WSJT-X quando você chama CQ, chama um DX, envia o relatório ou o 73 | bastante: alguém está chamando você, mas o indicativo dessa estação é lido de um sinal fraco: confira. `IC8TEM K1ABC FN42 a2` |
| **a3** | «IC8TEM K1ABC ???»: o seu indicativo e o do DX | durante o QSO, com um indicativo normal (sem `/` estranhas) na caixa DX Call, só perto da sua frequência RX ou TX: até 5 Hz em HF, 15 Hz em 6 e 4 m, 50 Hz a partir de 144 MHz (com o WSJT-X sempre 50 Hz) | boa: falta ler só o relatório, o R ou o locator. `IC8TEM K1ABC R-15 a3` |
| **a4** | a mensagem inteira «IC8TEM K1ABC RRR» | depois que você enviou o R e relatório (Tx3) ou RRR/RR73 (Tx4), à mesma distância da RX ou TX que a3 | o decodificador só confere se essa mensagem está lá: em geral certa, mas num sinal fraquíssimo pode ser falsa. `IC8TEM K1ABC RRR a4` |
| **a5** | a mensagem inteira «IC8TEM K1ABC 73» | como a4 | como a4. `IC8TEM K1ABC 73 a5` |
| **a6** | a mensagem inteira «IC8TEM K1ABC RR73» | como a4 | como a4. `IC8TEM K1ABC RR73 a6` |
| **a7** | os dois indicativos de uma linha decodificada 30 s antes (mesmo período, par ou ímpar), na mesma frequência e com o mesmo DT. O decodificador testa todas as continuações possíveis (relatório, R e relatório, RRR, RR73, 73, locator) e fica com a mais clara; se a linha anterior era um CQ, testa só o mesmo CQ. Vale para todas as estações, não só para o seu QSO | só FT8. Normalmente da fase tardia (decodificador MSHV), como «a7 (L)», mesmo com o AP desligado; no decodificador principal só com o multithread desligado, com o AP ligado e fora de Fox/Hound | média: se a estação parou ou mudou de frequência, pode ser um «fantasma» da linha anterior. Para o filtro a priori uma a7 não confirma outra a7. `IK0NHT K1ABC RR73 a7` |
| **a8** | uma lista de mensagens completas entre você e o DX: «IC8TEM K1ABC» sozinho ou com relatório (de −30 a +30), R e relatório, RRR, RR73, 73 ou locator, e «CQ K1ABC FN42» | só FT8, só na sua frequência RX (±5 Hz), com indicativo **e** locator do DX nas caixas, AP ligado, fora de Fox/Hound, e só se nesse período não saiu nenhuma linha a menos de 3 Hz da sua frequência RX | o decodificador escolhe a mensagem da lista mais parecida com o sinal. Serve para fechar um QSO difícil; com o «?» é pouco segura. `IC8TEM K1ABC R-18 a8` |
| **a9** | as outras ajudas do multithread: o CQ do DX que você está seguindo, com o respectivo locator («CQ K1ABC FN42»), os RR73 e 73 desse DX para qualquer estação («??? K1ABC RR73»), também com um indicativo composto; as mensagens do seu QSO esperadas perto da sua frequência RX; as ajudas em Hound. Também as linhas da decodificação de banda larga (MSHV) com um tipo de AP de 9 ou mais | FT8, decodificador multithread | a menos segura: confira sempre antes de responder. `W1XYZ K1ABC RR73 a9` |
| **aN d** | como aN (por exemplo «a3 d»): linha recuperada com a deriva e encontrada com essa ajuda a priori | FT8, recuperação da deriva (a partir de 144 MHz), com AP ligado | como a sigla aN; o filtro a priori a retém como as outras linhas AP. `IC8TEM K1ABC -15 a3 d` |

No Q65 a sigla começa com **q**:

| Sigla | O que dá como conhecido | Quanto confiar, exemplo |
|---|---|---|
| **q0** | nada: decodificação normal, não a priori | como uma linha sem sigla. `CQ K1ABC FN42 q0` |
| **q1** | «CQ ??? ???» | como a1. `CQ K1ABC FN42 q1` |
| **q2** | «IC8TEM ??? ???» | como a2. `IC8TEM K1ABC FN42 q2` |
| **q3** | «IC8TEM K1ABC ???», ou uma lista de mensagens completas entre você e o DX, como a8 | como a3 ou a8. `IC8TEM K1ABC -21 q3` |
| **q4** | «IC8TEM K1ABC RRR», depois que você enviou o R e relatório | como a4 (rara) |
| **q5** | a lista de q3, procurando também a deriva do sinal | como a8 (rara) |

O dígito depois da sigla Q65 conta os períodos somados pela média («q32» = q3 em 2 períodos). O «#» no final quer dizer que a estação (no modo pile-up Q65) indica que copiou a última transmissão do seu correspondente. O filtro a priori trata q1…q5 como a1…a9; q0 não.

Outros sinais na mesma coluna:

- **?** depois da mensagem, texto cinza: decodificação AP de baixa qualidade ou sinal no limite em FT8 e FT4 (em FT4 o motor sensível está sempre ligado desde a 1.19.0). Uma a8 recebe esse sinal quando a semelhança com a mensagem escolhida é fraca. Uma a7 nunca tem.
- **(L)**: a linha vem da fase tardia; pode vir depois de uma sigla («a7 (L)»). Sozinha não é uma ajuda a priori.
- **d**: linha recuperada com a deriva (veja «Deriva (a partir de 144 MHz)»). Se ela foi encontrada com uma ajuda a priori, a sigla vem antes do «d» («a3 d», veja a tabela) e o filtro a priori a retém como as outras linhas AP.

Nos outros modos: o **FT4** tem só a1, a2, a3 e a6 (a3 e a6 só a menos de 50 Hz da sua frequência RX, sem AP em Fox/Hound); o **FST4** tem a1, a2, a3 e a6; o **JT65** com AP tem «aN», com mais um dígito quando usa a média. Em Hound e nos concursos o conteúdo de a1…a6 muda um pouco (por exemplo a1 = «CQ TEST ???»), e em Hound o multithread marca a9 grande parte das suas decodificações AP.

## Ruído e interferências

- **NB2** (FT8, «com e sem»): uma passagem com o noise blanker e outra sem.
- **AGC −60 dB**: se o rádio não permitir mudar o AGC por CAT, há uma atenuação RX por software ajustável por banda.

# Cores, notificações e filtros

## Cores das linhas

As cores seguem o JTDX: **a cor se aplica sempre à linha inteira**.

- O **texto** diz o tipo de mensagem: CQ a preto, mensagens para você a vermelho e negrito, linhas dseu DX com outros a cinza.
- O **fundo** diz o que é novo: DXCC, quadrado, prefixo, indicativo, também «na banda» ou «no grupo de bandas».
- **Já trabalhados**: riscados.
- As cores são usadas em todas as linhas, inclusive relatórios, RRR e RR73.

A ordem de prioridade e as cores se mudam em **Configurações › Cores**, para todas as bandas ou por grupos (HF, VHF, UHF, Up).

### Tema escuro: linhas cinza e linhas em negrito

Nos temas escuros o texto normal é quase branco, por isso o cinza e o negrito chamam mais atenção do que no tema claro. Não são defeitos: dizem o que é a linha.

- **Cinza** (cor «outras mensagens padrão», #9eb3a9 por padrão no tema escuro, muda-se em Configurações › Notificações):
  - **seu DX** (o indicativo no campo DX) está em QSO com outra estação: as linhas dele ficam cinza, você vê que está ocupado e que não são para clicar;
  - com **«colorir cada linha»** ligado, todas as linhas de QSO entre outros (reportes, R-xx, RR73) que não são CQ ou 73;
  - as **decodificações incertas** (a priori com «?»), na cor «incerto».
- **Negrito**:
  - as mensagens **para você** (seu indicativo primeiro), na cor «meu indicativo» (verde claro no tema escuro, vermelho escuro no claro), como no JTDX;
  - as linhas que trazem uma **novidade** (DXCC, quadrícula, prefixo ou indicativo novos): a linha inteira fica com o fundo da cor da novidade.

As linhas CQ e 73 têm a cor de texto «CQ» (quase branco no tema escuro, preto no claro) e o fundo da novidade, se houver.


## Trabalhado por grupo de bandas

No cartão Filtros, **«Trabalhado = todo o grupo de bandas»**: um indicativo trabalhado numa banda do grupo (HF 1,8–28 MHz, ou a partir de 50 MHz) conta como trabalhado em todas. A partir de 50 MHz um DXCC ou quadrado novo na banda continua por trabalhar.

## Notificações

**Configurações › Notificações** tem os quatro itens do JTDX: outras mensagens padrão, RR73/73, texto e fundo invertidos, e as **marcas** (vermelho/azul, ocultar o carácter AP). Os **alertas sonoros** estão desligados por opção.

## Filtros

- **Ferramentas › Filtros: DXCC, quadrados, continentes…**: continentes como botões, DXCC e quadrados a mostrar ou ocultar, «só novos», e o botão **ocultar meu continente** (retirado dseu indicativo, como no JTDX). As linhas filtradas ficam no ALL.TXT; **as linhas para você passam sempre**.
- **Filtros de mensagens** (como no JTDX): ocultar texto livre, mensagens de concurso e de telemetria.
- **Só estações LoTW** e **Ocultar estações que não usam LoTW**.
- **Filtros UDP** (desligados por padrão): só os CQ e as mensagens para você vão para o JTAlert, GridTracker e semelhantes, nunca as decodificações incertas. Desde a 1.19.0 as linhas ocultadas pelos outros filtros são enviadas mesmo assim.
- **Bypass** (cabeçalho da Atividade da banda): mostra tudo por um momento; nunca fica ligado junto com Filtros e CQ/73.
- **Highlight callsigns, grids and countries** (destacar indicativos, quadrados e países), como no JTDX: as linhas que você procura em maiúsculas itálicas, na sua cor, sem ocultar nada.
- Quem chama você fica sempre em **vermelho** (fundo vermelho, texto preto) em todas as visões.
- **☰ › Decodificar › Lines to show › Hide partially transmitted messages** (linhas a exibir › ocultar as mensagens transmitidas pela metade; desde a 1.11.0, como no JTDX): se você trocar de mensagem nos 2 segundos depois do início da transmissão, a linha da mensagem enviada pela metade é substituída pela nova.

# Fazer um QSO

## Duplo clique e primeira mensagem

Um **duplo clique** numa decodificação prepara o QSO. Pode escolher começar com **Tx1** (indicativos e locator) ou diretamente com o **relatório** (Tx2). Com um **clique direito** numa linha escolhe «Chamar com o locator (Tx1)» ou «Chamar com o relatório (Tx2)» só para esse QSO.

Com indicativos compostos ou não padrão o Tx1 é obrigatório. Em Fox/Hound decide o duplo clique; com o Multi Answer ligado, o duplo clique põe a estação na fila.

## Sequência automática

- Funciona como no WSJT-X, mais a regra do JTDX: se a estação chamada não responder e responder uma estação chamada nos últimos 2 minutos, a sequência automática **a segue** (linhas `W2` no registro). Não vale sob o Multi Answer por slots.
- A TX não inicia se for tarde demais: em FT8 dentro de 4,5 s do início do período, em FT4 dentro de 1,8 s. Para lá disso a mensagem truncada já não poderia ser decodificada.
- O QSO é registado como no WSJT-X. Com o Multi Answer o mesmo indicativo não é registado duas vezes em 10 minutos.
- **Tx CQ**: a frequência do CQ ao lado só pode ser digitada com **Tx CQ** ligado. Com um indicativo composto fora da lista curta **Tx CQ** fica cinza; desde a 1.11.0 fica cinza na hora, também quando você fecha as Configurações ou troca de subperfil.

## Procurados e DXpeditions

**Acessórios › FT8/FT4 › Listas Procurados (W&P) e DXpedition…**: indicativos, prefixos (com `*`), entidades DXCC e locators. As linhas correspondentes tomam sua cor. Quando regista um QSO com uma estação procurada, ela sai sozinha da lista.

Fox, Hound, SuperFox e SuperHound são escolhidos em **☰ › Automation › DXpedition (Fox/Hound)** (também em *Decodificar › Modo*); um botão vermelho mostra o estado. Ao sair do FT8, Fox e Hound se desligam junto com Iniciar Tx.

# Multi Answer

O **Multi Answer** (do MSHV de LZ2HV) responde a várias estações: uma após outra, ou juntas em **slots simultâneos** como o Fox do WSJT-X. Ligue-o com **Acessórios › FT8/FT4 › Multi Answer** ou **☰ › Automation › Multi Answer**; as opções estão em **Opções do Multi Answer…**. Desde a 1.19.0 ele está sempre desligado quando o NBMODES abre: é preciso ligá-lo a cada vez.

## A fila

As estações que chamam você entram numa fila, ordenada assim:

1. as estações com **«Responder agora»** (clique direito numa linha);
2. as estações **a meio do QSO** (já lhe enviaram R+relatório ou RRR);
3. depois conforme sua escolha: novidades (DXCC, quadrado), a mais distante, a mais forte ou a ordem de chegada.

As estações já trabalhadas são saltadas. Duplo clique numa linha = pô-la na fila; Ctrl+clique = retirá-la. Se clicar numa estação que não o chamava, o QSO começa no Tx1.

## Slots simultâneos e mensagens compostas

- Com vários slots, os sinais se somam a 60 Hz de distância, como o Fox. Duas estações recebem resposta juntas com a mensagem composta **SMSG** («C1 RR73; C2 <EU> relatório»), só com indicativos padrão.
- Os indicativos compostos ou não padrão são enviados entre **< >** como faz o WSJT-X.
- Com menos QSO do que slots, um **slot livre chama CQ** (como no MSHV).
- As marcas dos slots e da fila se veem no espectro.

## Limites e desbloqueio

Sem desbloqueio, vários slots só são permitidos em HF a mais de 4 kHz das frequências padrão. Em VHF (≥ 50 MHz), perto das frequências padrão e com FT8 Activity há **1 slot**. A caixa **Desbloquear** (como no MSHV-IC8TEM) retira estes limites: use-a com critério.

## Fase tardia e Multi Answer

- Uma chamada encontrada pela fase tardia dentro de 3 s, com a fila vazia, recebe resposta logo no mesmo período.
- As decodificações lentas de períodos passados **vão sempre para a fila** para o período seguinte.
- O Multi Answer só para com Interromper Tx, o watchdog ou um erro. Cada escolha está no registro (linhas `MULTI ANSWER`).

# Caça W&P+

O **Caça W&P+** (dos derivados do WSJT-Z) procura estações interessantes e as chama sozinho. Ligue-o com o botão **Caça W&P+** do cartão QSO (também em **☰ › Automation**); o botão ⚙ abre as opções.

- **Fila prioritária**: Ctrl+duplo clique numa linha (▶ n no fim da linha).
- **Escolha da seguinte**: DXCC, quadrado ou banda novos, com SNR, LoTW, continente («fora do meu continente») ou «a mais distante»; primeiro as que o ouvem no PSK Reporter (📶).
- **Pounce**: até 8 chamadas a uma estação, depois passa à seguinte; nunca duas vezes a mesma estação na banda.
- **Auto CQ**, **Auto Answer** (quem responde aseu CQ vem logo depois da fila), alternância, limite de QSO, escuta sem TX, RR73 rápido, paragem por inatividade.

A Caça e o Multi Answer **não funcionam juntos**: ligar um desliga o outro. O FT8 Activity também desliga a Caça. Cada escolha está no registro (linhas `CACCIA`).

# FT8 Activity de quarta-feira

Para a noite do **ft8activity.it**: **Acessórios › FT8/FT4 › FT8 Activity de quarta-feira**.

- Ao ligá-lo, escolha a **hora de início da noite**: os QSO anteriores não contam como já trabalhados. O log não é alterado.
- Um só slot, sem SMSG. O quadro conta QSO, multiplicadores (quadrados de 4 caracteres) e pontuação.
- Ao ligá-lo o NBMODES verifica o **CALL3.TXT** e lança todas as atualizações (LoTW, CALL3, locators em falta do G7VRD) com um resumo.
- **Dia e horário** (*Opções do FT8 Activity…*): recomenda-se sempre **quarta-feira 17:00–21:00 UTC**, que é também o valor padrão; é possível escolher outros dias e horários, sempre em UTC. Se estiver ligado na inicialização mas hoje não for o dia escolhido, fica desligado nesse dia e volta sozinho na próxima vez.
- **Extrato ADIF para enviar**: no horário de fim aparece o resumo da noite com a pergunta «Quer o extrato ADIF do log para enviar?»; a mesma pergunta é uma caixa de seleção na janela de fechamento do programa. Respondendo sim, você escolhe onde salvá-lo (`FT8Activity_<date>_<call>.adi`) e o arquivo se abre. Com «Parar o FT8 Activity sozinho no horário de fim» o placar também para.
- **Locator do QSO**: com a atividade ligada, o locator registrado vem da comparação das fontes, nesta ordem: decodificações, chat ON4KST (se você estiver conectado), PSK Reporter, cluster DM4X. Uma fonte inferior só pode refinar o locator de 6 caracteres dentro do mesmo quadrado. A comparação está no registro detalhado (linhas «FT8 Activity, locatore»).

# Meteor scatter

## MSK144

- **Período T/R por banda**: 30 s em 2 m, 15 s em 6 e 4 m (ajustável). As mensagens curtas **Sh** estão desligadas por padrão. O **F Tol** está no máximo por padrão (500 Hz).
- **Todos os pings**: cada ping com seu próprio SNR, como no MSHV.
- **Decodificadores MSK144** (*Decodificar › Decodificadores MSK144*): **Automático** (por padrão) usa sempre o WSJT-X e o MSHV juntos, também nos PCs lentos; também pode escolher WSJT-X + MSHV, só WSJT-X ou só MSHV. Com os dois, as linhas são marcadas **(W)**, **(M)** ou **(WM)** se ambos as encontrarem. Os dB do MSHV são convertidos para a escala do WSJT-X.
- **Arquivos WAV**: com «Gravar decodificados», um WAV curto por cada ping decodificado (0,5 s antes e 1,5 s depois), não o período inteiro.
- **ZAP e NB2**: retiram as portadoras fixas e os impulsos curtos sem tocar nos pings.
- Nos modos MS o **AGC tem de estar desligado**: o NBMODES o pede com uma janela e o desliga por CAT quando pode.

## Tela MS

Nos modos meteor scatter se abre o **tela MS** (em vez do Gráfico rápido do WSJT-X):

- ampliação do ping e período inteiro com cascata e curva de potência;
- linhas vermelhas nas decodificações e **lista de todos os pings do período**, também os não decodificados (linha cinza com «—»): **duplo clique** num ping não decodificado = decodificá-lo, clique direito = janela estreita ou dupla;
- por baixo da lista a **estatística da sessão**: períodos com pings, pings encontrados e decodificados (%), linhas, duração média e máxima, melhor sinal;
- **clique esquerdo** num ping = decodificação estreita, **clique direito** = decodificação mais larga, sempre na profundidade máxima;
- caixa **Auto (rede neuronal)**: uma pequena rede reconhece meteoros, aviões, faíscas e portadoras e escolhe sozinha as zonas a decodificar de novo, com uma fração do CPU.

Desde a 1.11.0 a janela do display MS é um terço menor, com o texto do mesmo tamanho.

## FSK441, JTMS, ISCAT, JT6M, FSK315 e MSKMS

Estes modos usam os **decodificadores e geradores do MSHV** dentro do NBMODES, em recepção e em transmissão. O modo se escolhe no tela MS. As linhas vão para a Atividade da banda e para o ALL.TXT com o nome do modo. O decodificador do MSHV já mostra todos os pings.

## Pontos quentes

Nas linhas dos modos MS aparecem os **ângulos dos pontos quentes** A e B (azimute direto ± δ, tabela AMS), como no MSHV.

## Macros como no MSHV

As macros Tx1–Tx7 como no MSHV (também para MSK144, FT8, FT4, Q65 e JT65) ficam na aba **Macros Tx** das Configurações; **☰ › Ferramentas › MS macros (as MSHV)…** (macros MS como no MSHV) abre essa aba. As macros padrão geram as mesmas mensagens de antes.

# EME

- **Q65 Pile-up** (*Decodificar › Q65 Pile-up (DXpedition EME)*): lista de quem chama no cartão Q65, clique = chamar, # = copiou você, FTOL múltiplo.
- **Janela EME…** (*Acessórios › EME*): tabela de spots VHF+ com azimute e elevação da Lua para você e para o DX, Dgrd e a marca ✓ quando a Lua é visível para ambos. Duplo clique = indicativo DX.
- **Abrir chat EME (emechat.com)**: se abre no navegador externo (Edge). Se o Edge ou o WebView2 derem problemas, use **Reparar Edge / WebView2…**.
- **Temperaturas de ruído EME…**: a temperatura de ruído do receptor por banda, usada no cálculo do Dgrd.

# VHF: tropo, aviões, chat e rotor

## Aircraft scatter

**Acessórios › Aircraft scatter**: a partir de 144 MHz, com o locator do DX, o NBMODES lê as posições dos aviões (adsb.fi, OpenSky como reserva) e avisa quando um avião atravessa o volume comum. A janela mostra avião, altitude (FL e metros), início e duração da janela e o Doppler. As opções excluem os aviões abaixo dseu horizonte e os de ângulo de chegada alto demais; pode enviar as janelas ao DX por KST. A janela **☰ › Ferramentas › Aircraft data (exchange with the services)…** (dados dos aviões, trocas com os serviços) mostra cada troca com adsb.fi, VHF e Superiori e OpenSky.

## Chat KST

**Acessórios › Chat & Cluster › Chat KST…**: cliente ON4KST em três painéis (mensagens, estações, escrita), com distância e azimute de cada estação, um ponto de avião (roxo = agora, vermelho = dentro de 3 minutos) e um quadrado verde se a estação estiver confirmada no PSK Reporter. A senha fica só no cofre de credenciais do Windows. Em 160/80 m usa a sala Low Band.

## DX cluster

**Acessórios › Chat & Cluster › DX cluster…**: janela com filtros de banda e modo; clique = QSY e indicativo DX, duplo clique = chamar. A partir do clique direito numa decodificação pode enviar um spot ao cluster ou ao DXSummit (sempre com confirmação). A janela **Telnet cluster** mostra o texto do servidor.

**Cluster DM4X** (dm4x.ddns.net:8500, spots do PSK Reporter): conecta-se sozinho quando o sublinhado do PSK Reporter está ligado, com o seu indicativo e «-7». Quem publica um spot seu fica sublinhado em amarelo na hora, por 30 minutos; o locator de 6 caracteres declarado por quem faz o spot corrige o CALL3.TXT. A conexão é aguardada por até 60 s, e as novas tentativas são feitas a partir de 60 s.

## Quem me ouve e alerta tropo/Es

- **Acessórios › Janelas › Quem me ouve (PSK Reporter)…**: país, estações, distância, SNR e azimute da última meia hora.
- **Alerta tropo/Es**: se suas decodificações mostrarem distâncias acima de 800 km em 2 m ou acima de 1500 km em 6 m, o NBMODES avisa com a direção e as estações. Usa só suas decodificações, sem rede.

## Rotor

**Ferramentas › Rotor (rotctld)…**: com o servidor rotctld do Hamlib, um duplo clique numa decodificação roda a antena para o DX; um aviso indica quando o DX está fora do lóbulo. Para o aircraft scatter há também o PstRotator por UDP (porta 12040).

**☰ › Ferramentas › Station (rotator, power, SWR)…** (estação: rotor, potência, ROE) reúne em uma única janela o rotor (girar, parar, apontar para o DX, caminho longo) e o medidor de potência do rádio. Nos modos meteor scatter o rotor pode apontar para os pontos quentes A/B.

# Satélites e crossband

**Ferramentas › Crossband RX/TX (satélites, split)...** serve para receber e transmitir em bandas diferentes:

- **QO-100** (FT8/FT4, não inversor);
- **RS-44** (inversor: a subida vai em LSB);
- **160 m Ásia** (split 1840/1908 kHz);
- um **par personalizado**.

Como funciona:

1. É preciso **Operação Split «Rádio» ou «Simular»**: RX e TX vão para o rádio em separado.
2. Os osciladores de transverters, conversores ou LNB vão em **Configurações › Frequências**: desvio RX na banda de descida, desvio TX na banda de subida.
3. O par só está ativo quando o mostrador RX está perto da sua frequência. Sob a frequência aparece «⇄ TX … MHz» (laranja se a TX fosse recusada).
4. **A transmissão nunca é automática** e é recusada se o rádio não estiver na frequência TX calculada ou a subida estiver fora do transponder.
5. O QSO é registado como o LoTW o quer: subida em FREQ/BAND, descida em FREQ_RX/BAND_RX, PROP_MODE SAT e SAT_NAME.

A **correção RX** compensa a deriva do LNB do QO-100: ajuste-a até o farol cair onde deve.

# SDR e escuta de banda larga

## Fontes SDR

**Arquivo › Fonte de recepção SDR…** liga um SDR em vez (ou ao lado) do áudio do rádio:

- **SDRplay** (RSP1 e família) com a API do SDRplay instalada à parte;
- **TCI I/Q** (ExpertSDR, SunSDR);
- **ExtIO** para HDSDR, incluindo a saída I/Q do IC-7610 com a DLL da Icom; a DLL precisa ter a mesma arquitetura do NBMODES (DLL de 64 bits com a versão x64, de 32 bits com a versão x86);
- **RTL-SDR por rede (rtl_tcp)**: endereço e opções no campo «Arquivo ou DLL», por exemplo `192.168.1.20:1234 gain=30 ppm=-2`; vazio = 127.0.0.1:1234;
- **KiwiSDR** (I/Q ou áudio) pela rede, só recepção;
- **SpyServer** (Airspy, HF+, RTL-SDR) pela rede, só recepção;
- **SDRangel** pela API REST.

Os SDR que o NBMODES não controla diretamente são controlados com o SDRangel.

### Escuta dupla

A partir do mesmo fluxo I/Q o NBMODES pode escutar **duas frequências ao mesmo tempo** (por exemplo MSK144 em 144,360 e FSK441 em 144,370), com dois decodificadores e dois telas MS. Continua a haver uma só transmissão, a partir do rádio.

## Escuta de banda larga HF

**Ferramentas › Escuta em banda larga HF (SDR)…** decodifica muitos canais ao mesmo tempo para encontrar onde trabalham as DXpeditions:

- escreva as frequências separadas por vírgulas, também com o modo (`14.074, 14.080 FT4, 14.090 FT8+FT4`), ou use **Preencher** para um canal a cada 2,8 kHz em todo o segmento digital;
- os modos podem ser FT8, FT4, FT2 ou mistos (FT8+FT4, FT8+FT4+FT2);
- o separador **DX ouvidos** destaca os DXCC novos; os spots para o cluster ou o DXSummit pedem sempre confirmação; o PSK Reporter é opcional e está desligado;
- a aba **DX alerts** (alertas DX) tem uma linha para cada DX a chamar, com as bandas e os modos em que ele é ouvido;
- uma pequena rede neuronal olha para o espectro de cada canal e dá prioridade aos que têm sinal.

**Quantos canais?** Num PC antigo (2 núcleos, 4 GB): no máximo cerca de **8 canais FT8 ou FT4, ou 4 FT2, ou 4 FT8+FT4**. Num PC recente: até 20 canais FT8 ou FT4. Se o PC não acompanhar, a linha de estado diz «N períodos saltados».

# Log e serviços de rede

- **Log ADIF**: como no WSJT-X. «Já trabalhado» se lê diretamente do log ADIF.
- **QRZ Logbook e Club Log**: *Arquivo › Log › Envio do log (QRZ, Club Log)*. No fim do QSO é enviado; as credenciais ficam no cofre; se um envio falhar fica numa fila.
- **Opções do JTDX** (desligadas por padrão): distância no comentário do QSO, duplo clique que copia o indicativo, DX Call e Grid vazios à saída.
- **Horário de bandas FT8**: uma tabela de 24 horas UTC com a banda de cada hora; a mudança nunca acontece durante a TX ou um QSO.
- **CALL3.TXT e LoTW**: *Arquivo › Listas e bases de dados* atualiza o CALL3.TXT e a lista LoTW, também todos os dias, e preenche os locators em falta a partir do G7VRD. O CALL3.TXT instalado com o programa já contém os locators fixos dos logs do IC8TEM (bloco `// [NBMODES-FISSI]`), o vhf.csv e o call3 do JTDX; na primeira inicialização de uma versão nova o seu CALL3.TXT é reescrito uma única vez (o anterior fica em CALL3.bak). As suas entradas manuais ficam acima de tudo. Desde a 1.11.0 o CALL3.TXT é lido em uma fração de segundo; os locators aprendidos são salvos no máximo uma vez por hora e ao fechar, e enquanto a lista é relida a barra de status mostra «Preparing the callsign list…» (preparando a lista de indicativos…).
- **Locators mudados**: quando uma estação transmite um locator diferente do do CALL3 durante pelo menos 3 períodos em 2 minutos diferentes, o NBMODES o atualiza. Uma pequena rede aprende com os resultados reais e só pode ficar mais exigente.

# Ferramentas de controlo

## Registro detalhado

Cada versão de teste escreve o registro detalhado `NBMODES-verbose.log` na pasta de dados (`%LOCALAPPDATA%\NBMODES-IC8TEM`), com as horas em **UTC**. Contém as características do PC, cada decodificação, cada escolha da sequência automática, do Multi Answer, da Caça e da fase tardia, cada opção mudada (antes → depois) e as medidas dos recursos. É a primeira coisa a enviar quando algo corre mal.

As linhas antigas vão para a pasta `verbose-archive`, um arquivo por dia; desde a 1.11.0 os arquivos mais antigos do que **Manter no arquivo morto** (30 dias por padrão) são apagados sozinhos. O arquivo atual nunca é apagado.

## Relatar um problema

**Ajuda › Relatar um problema…** prepara um zip com o registro detalhado, o ALL.TXT e capturas de tela, para enviar ao IC8TEM.

## Quando o NBMODES não responde

Desde a 1.11.0 o NBMODES vigia a própria janela. Se ele ficar travado por **60 segundos** (mais tempo logo depois de iniciar, com uma janela de diálogo aberta ou durante operações longas), prepara sozinho o pacote de suporte e o salva na **Área de Trabalho** (ou em Documentos), depois abre a janela **«NBMODES is not responding»** (o NBMODES não está respondendo) com o lugar onde colocou o pacote, para enviar ao IC8TEM com algumas palavras sobre o que você estava fazendo. Escolha **Wait** (aguardar; se o NBMODES se recuperar, a janela some sozinha) ou **Fechar** (o NBMODES fecha na hora). O NBMODES nunca fecha sozinho.

## Recursos

**Ajuda › Recursos (RAM e CPU)…** mostra RAM e CPU de cada processo em percentagem do PC. Acima de 30 % (média de 60 s) dispara um aviso. As mesmas medidas estão no registro (linhas `RISORSE`) a cada 5 minutos.

## Atualizações automáticas

**Ajuda › Atualizações automáticas…** (só no Windows): o NBMODES consulta o GitHub cerca de 90 segundos depois de **cada inicialização** e depois, enquanto estiver aberto, **a cada 24 horas**; se o GitHub não responder, tenta de novo depois de uma hora. **Verificar agora** sempre funciona. Ele olha só as versões oficiais. Ele baixa sozinho a versão nova, verifica (SHA-256) e pergunta **«Install now?»** (instalar agora?). Com **Install now** o NBMODES fecha e reinicia **na hora** com o mesmo rádio, se a estação estiver parada. Se você estiver transmitindo, se Iniciar Tx estiver ligado ou se houver outra janela aberta, um aviso diz o que fazer; se você não fizer nada, a atualização começa sozinha depois de 2 minutos com a estação, o mouse e o teclado parados; com **Mais tarde** pergunta de novo na próxima inicialização. Antes de instalar, guarda uma cópia de segurança e, se algo der errado, volta à versão anterior. A cópia de segurança (pasta `.nbm-old`) é apagada na primeira inicialização bem-sucedida da versão nova; se a versão nova não iniciar, reinstale a anterior pela página de versões (releases). Nunca interrompe uma transmissão. Não é preciso nenhum token do GitHub. A partir da 1.9.0 ou da 1.10.0, instale a versão atual uma vez manualmente (veja «Como passar para a 1.11.0»). A opção se chama **Check, download and verify by itself, then ask before installing** (verificar, baixar e conferir sozinho, depois perguntar antes de instalar) e vem ligada por padrão.

## Arquivos salvos

«Remover arquivos salvos após 30 dias» e «Manter os WAV salvos» apagam só os arquivos com os nomes que o programa dá a eles, nunca outros arquivos da pasta. Desde a 1.19.0 os WAV salvos ocupam no máximo 5 GB, ou o tamanho que você escolher em *Arquivo › Salvar › Espaço máximo para os WAV salvos*.

## Benchmark dos decodificadores FT8

**Exibir › Benchmark dos decodificadores FT8…** mostra, para cada período FT8, de onde vem cada decodificação:

| Coluna | Significado |
|---|---|
| Data e hora UTC, banda, MHz, modo | o período |
| Decodificador | *beta8* (decodificador de um fio) ou *multithread* |
| Total | todas as linhas do período |
| b8 passagem 1, 2, 3 e total b8 | as três passagens do decodificador FT8 do WSJT-X 3.3.0-beta8 |
| SD | o decodificador SD do decodificador multithread |
| BP+OSD | o LDPC normal do decodificador multithread |
| FT8S | o decodificador FT8S do decodificador multithread |
| Outras | recuperação da deriva, NB2, a7, a8 |

As passagens beta8 só existem com o decodificador de um fio; SD, BP+OSD e FT8S só com o multithread. Os totais estão no fundo da janela. Os mesmos dados vão para o arquivo **NBMODES-decoder-benchmark.csv** (ao lado do ALL.TXT, se abre com o Excel ou o LibreOffice) e para o registro detalhado (linhas `BENCHMARK DECODER`). As decodificações da fase tardia não são contadas aqui: têm suas próprias linhas `FASE TARDIVA`.

## JTDX em paralelo

**Ferramentas › Testes e comparações › JTDX em paralelo (comparação)**: abre o JTDX sem CAT nem PTT sobre o mesmo áudio e compara as decodificações período a período. Ao fechar tudo volta ao que era.

# Problemas frequentes

| Sintoma | O que verificar |
|---|---|
| Nenhuma decodificação | Cartão Estado: há áudio? Relógio vermelho? (diferença NTP acima de 0,5 s) |
| Decodificações atrasadas, períodos perdidos | *Decodificar › Potência do PC*: deixe a redução de candidatos em Automática; feche outros programas; veja as linhas `NBM decode load level` |
| «CAT: faltam respostas» | Outro programa usa a mesma porta CAT: ligue-o ao servidor rigctld do NBMODES |
| A TX não inicia | Watchdog expirado? Tarde demais no período (acima de 4,5 s em FT8)? Crossband ativo sem split? |
| Banda recusada pelo rádio | O rádio não tem essa banda: escolha outra frequência ou um transverter |
| Linhas AP que chegam atrasadas | É o filtro a priori: espere a confirmação ou baixe o limiar no benchmark |
| A janela não cabe no tela | *Exibir › Disposição da janela principal › Automática* e, abaixo de 1600×900, *Tela pequena*; ou a visualização compacta ou a visão JTDX |
| As atualizações não chegam (1.9.0 ou 1.10.0) | Instale a 1.19.0 uma vez manualmente com o instalador x64 ou x86 do GitHub |
| Um segundo NBMODES não consegue transmitir («só escuta») | Outro NBMODES controla o mesmo rádio: feche-o e reinicie este |
| O rádio não responde, quadro vermelho depois de 45 s | Desconecte o cabo USB do rádio por alguns segundos (ou desligue e ligue o rádio): o NBMODES reconecta sozinho |
| O programa fecha ou bloqueia | Se ficar travado por 60 s, a janela «NBMODES is not responding» prepara um zip na Área de Trabalho: envie-o ao IC8TEM. Caso contrário, *Ajuda › Relatar um problema…* e envie o zip |

# Atalhos úteis

| Tecla | Ação |
|---|---|
| F1 | Guia do usuário do WSJT-X online |
| F2 | Configurações |
| F3 | Atalhos de teclado |
| Ctrl+Shift+M | Menu ☰ (todas as visões) |
| Esc | Interromper TX |
| Alt+F1…F6 | Iniciar TX e enviar Tx1…Tx6 |
| Ctrl+Shift+P | Vista compacta |

A lista completa está em **Ajuda › Atalhos de teclado** e **Ajuda › Comandos especiais do mouse**.

# Agradecimentos

O NBMODES-IC8TEM é software livre (GPL-3.0) de **IC8TEM**, baseado em:

- **WSJT-X** de K1JT, K9AN, G4WJS e a equipe WSJT;
- **JTDX** (cores, filtros, sequência automática, traduções);
- **MSHV** de LZ2HV (Multi Answer, modos meteor scatter, decodificadores FT8/FT4);
- **WSJT-Z** e seus derivados (Caça WP+);
- **VU2CPL** (ideias para a base comum);
- **MadModem** de IZ6NNH (recuperação da deriva).

Um agradecimento especial aos **beta testers**:

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Emiliano, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG · Stefano, IK2JUG · Salvo, IT9SVJ · Oreste, IZ8EDJ · Luca, IZ5MMT · I2SVA · Rick, DV6YDG · Carlo, IZ1KGY · Massimo, I5MZY · Felipe, CE3SX · Paolino, IK6BFH · IK4ICZ · Steffen, DD0VF · Davide, IZ8ESX; Francesco, IK0XBX · Andrea, IW0QOX · Mario, IC8AIK

e a todos os radioamadores que experimentam as versões de teste e enviam seus registros.
