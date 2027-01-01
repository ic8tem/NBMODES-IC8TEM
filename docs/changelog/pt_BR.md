# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · **Português (Brasil)** · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Novidades da 1.19.0

### Decodificação

- **MSK144:** o decodificador do MSHV agora também trabalha em MSK144, junto com o do WSJT-X. E mais: ajuda dos dois indicativos conhecidos (marca «a2»), busca do sinal fraco embaixo do forte e correção de erros mais profunda. Tudo se soma ao que já era decodificado.
- **FSK441:** uma linha «(N)» inteira com os dois indicativos corretos avança o QSO. As linhas sem nada reconhecível ficam em cinza. **Não lidos: N** guarda os últimos 20 pings que não foram lidos: um clique tenta de novo.
- **FT8, mais sinais fracos:** mais passadas na fase tardia, as mais pesadas só nos PCs rápidos. Os sinais no limite ficam em cinza com «?»: não iniciam nenhuma resposta automática e não vão para o PSK Reporter.
- **FT8, dB como no WSJT-X:** os reportes enviados às estações fortes são mais altos do que antes.
- **FT4:** mais uma passada para os sinais fracos e menos trabalho para o PC. O motor sensível está sempre ligado e não há nada para escolher.
- **QO-100 e satélites:** com **Recuperação de drift** ligada, os sinais FT8 que escorregam em frequência são recuperados, a partir de 144 MHz. Desligada por padrão, só para PCs rápidos.
- **Q65:** dá para ver quantos períodos já foram somados na média. Em EME, um aviso chega 10, 3 e 1 minuto antes do fim da janela lunar comum.
- **O quanto uma linha é segura:** deixe o mouse parado sobre uma linha FT8 ou FT4 e a dica diz «segura», «boa» ou «no limite».

### Segurança na transmissão

- **Guardião do PTT** (Windows): um pequeno programa à parte solta o PTT se o NBMODES travar ou for fechado à força.
- **TX sem o operador:** a transmissão é interrompida após os minutos que você escolher. Desligado por padrão, em Configurações › Geral.
- **Decodificador que não reinicia:** o NBMODES continua aberto, interrompe a TX e tenta de novo após 5, 15 e 60 segundos. Em MSK144 você pode continuar transmitindo.
- **Multi Answer** está sempre desligado quando o NBMODES abre.
- **Fechamento durante um QSO:** você pode escolher **Fechar no fim do QSO**.
- **Hound:** os minutos de chamada são definidos nas Configurações.

### Janelas

- **Menu sempre à vista** (IK0NHT, Pierluigi): a caixa que o escondia não existe mais.
- **Estações já trabalhadas riscadas em todas as mensagens** (IZ8EDJ, Oreste), não só em CQ e 73.
- **Aviso «está chamando você»** (IZ0BTV, Simone): com «CQ: None», ele fica na tela enquanto alguém estiver chamando você. Se houver vários avisos, eles se revezam.
- **Dois temas de alto contraste**, preto e branco, e temas escuros mais legíveis.
- **Ctrl e a roda do mouse** mudam o tamanho das decodificações. As linhas alternadas estão no menu Exibir.
- **Escuta dupla** (IK0NHT): «[S]» marca as linhas ouvidas só pelo SDR. A escuta em banda larga agora cobre também 160 e 80 metros.

### Log, rede e arquivos

- **eQSL, QRZ e Club Log:** sem rede, os QSOs esperam e saem sozinhos. **Não enviados**, na janela Log, diz quais faltam e por quê. Depois de uma correção, o NBMODES pergunta se deve enviar o QSO de novo.
- **Senha do eQSL** no chaveiro do sistema, não mais em texto aberto. Se você voltar a uma versão mais antiga, terá de digitá-la de novo.
- **Estados dos EUA por banda:** uma tabela dos estados trabalhados e confirmados, no menu da janela Log.
- **JTAlert e GridTracker** recebem também as linhas ocultadas pelos filtros. Outro programa não pode mais fechar o NBMODES.
- **KiwiSDR:** o que ele ouve não vai mais para o PSK Reporter nem para o LiveCQ.
- **Arquivos WAV salvos:** no máximo 5 GB, ou o tamanho que você escolher. Na primeira vez, um aviso chega três dias antes de qualquer exclusão.
- **Últimos 10 minutos de áudio** para decodificar de novo. Desligado por padrão.
- **Configurações danificadas:** o NBMODES restaura sozinho a cópia de um dia anterior e avisa você.
- **Configurações do WSJT-X** podem ser importadas como perfis completos.

### Mais leve

- Os motores do MSHV reservam 71-78 MB a menos de memória, e o log detalhado é gravado no disco com muito menos frequência.

Essas funções foram testadas em um PC, ainda não no ar. Se você usá-las, conte-nos como foi.

---

## Novidades da 1.18.0

### QSO e decodificação

- **Multi Answer, TX que ficava desligada** (IZ0BTV, Simone): o NBMODES agora volta sozinho ao CQ, também quando a outra estação não recebe seu RR73 e repete o reporte. O log diz por que a TX desligou. O RR73 é enviado de novo na hora, também com «CQ:» desligado.
- **Multi Answer com vários slots** (IW0QOX, Andrea): as estações que já fecharam o QSO recebem 73, não outro RR73.
- **Locator duvidoso:** em FT8 e FT4 uma marca «⚠» indica um locator longe do país do indicativo. A linha permanece, mas não conta como quadrícula nova.
- **Indicativo e locator sem CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» não aparece mais como Japão; o país é o do indicativo.
- **Clique duplo no 73 de um indicativo composto** (IZ7NLJ): numa linha como «IU5SEY/7 \<E21EIC\> 73» agora E21EIC é chamado. Antes o DX anterior era mantido e recebia o 73.
- **MSK144:** mais uma tentativa nos pings em que a fase do sinal se desloca. Ela se soma ao decodificador anterior sem alterá-lo.
- **FSK441, segundo decodificador (N):** agora ligado por padrão, e ligado uma vez também para quem atualiza. Se você o desligar, ele continua desligado.
- **FT8, menos reportes errados:** sumiram os que o decodificador trazia do período anterior.
- **Aviso Hound:** uma mensagem avisa se o Hound ou o SuperHound está ligado na frequência de chamada normal de FT8.

### Janelas

- **Janelas que se adaptam melhor:** no mesmo tamanho o visual é sempre o mesmo, e os botões encolhem em vez de passar da borda.
- **Os mesmos comandos em todas as visualizações.** Os de um só modo aparecem apenas nesse modo.
- **Contador de QSOs e quadrículas** para o modo em uso.
- **Janela Log ordenada por data e hora** (IC8FAX).
- **Cor em todas as linhas** (IK3BNO, Emiliano): ligada de fábrica, e uma vez também para quem atualiza.
- **Cascata com a escala em cima** (IC8AIK, Mario): opcional, no botão de linhas e hora do espectro.
- **Temas escuros:** o verde de «já trabalhado» é mais escuro e dá para ler o texto.
- **Indicativos entre \< \> menores** (IZ7NLJ): uma opção do menu Exibir, desligada por padrão. As linhas longas ocupam menos espaço e fica mais fácil ler o país.
- **Lista de frequências** (IZ7NLJ): em Configurações › Geral você escolhe a fonte e o alinhamento. A página Frequências tem três abas internas e os filtros Banda e Modo, e dá para ler até em 1024x768.
- **Visão JTDX** (IZ7NLJ): a barra entre as duas janelas de decodificações pode ser arrastada mais para a direita.

### Rádio e SDR

- **Clique no modo** (IK0NHT, Pierluigi): devolve o rádio ao modo de dados se outro programa o deixou em LSB ou CW.
- **IC-7610 como SDR** (IK0XBX): uma única entrada, «IC-7610 (automático)», encontra sozinha o caminho certo.
- **KiwiSDR e SDR em rede:** cole o endereço da página web; os últimos receptores usados e os favoritos ficam guardados.
- **MAP65 e QMAP com mais receptores:** RTL-SDR, Airspy, HackRF, SoapySDR e HPSDR, também com duas antenas. O Linrad funciona como antes. Eles seguem o rádio mesmo com o SDR na saída de FI dele.
- **Banda larga em abas** (IK0NHT): HF e 50 MHz, VHF com transverter, MAP65 e QMAP, cada um com seus canais.
- **MSKMAP, experimental:** um programa à parte que decodifica MSK144 em toda a largura do SDR. Com um clique duplo em uma estação, o NBMODES vai até lá com o indicativo já preenchido; quem liga a TX é você.
- **Perfis** (DK5EW): o indicativo e o locator já vêm preenchidos, e um botão cria o perfil para outro rádio. **Transformar em perfil para um rádio…** dá rádio e áudio próprios a um perfil que só mudava o indicativo.

### Rede e log

- **LiveCQ de N6NU:** você pode enviar suas decodificações e ler as dos outros. Desligado por padrão.
- **DX cluster** (IC8FAX): fonte à escolha, configurações na mesma janela, spot automático de cada QSO (desligado por padrão).
- **LoTW** (DD0VF, Steffen): uma data final à escolha, e as opções também abrem pelos Filtros.
- **QRZ e Club Log** (IU8MHG, Gianni): os espaços copiados junto com a chave são removidos, e a chave pode ser digitada de novo pelo menu.
- **Importar QSOs do Log4OM e do CQRLOG:** frequência, dia e hora certos. Quem já tinha importado do CQRLOG ou de outro log SQLite deve apagar esses QSOs antes de importar de novo, senão ficam duplicados.
- **Estado dos EUA mais exato:** quando uma quadrícula abrange vários estados, o locator do CALL3 é usado, e o estado vai também para o log. **Completar os estados dos EUA que faltam…**, no menu da janela Log, completa os QSOs antigos: primeiro mostra os números e pergunta.
- **Arquivos WAV salvos** também por apenas **1 dia**: Arquivo › Salvar › Manter os WAV salvos.

### Mais leve

- A gravação de CALL3.TXT a cada hora passa de cerca de 3,5 para 0,3 segundo. O painel de comandos não é mais medido de novo a cada início e fim de TX. Fora de FT8 e FT4 são liberados cerca de 50 MB.

Essas funções foram testadas em um PC, ainda não no ar. Se você usá-las, conte-nos como foi.
