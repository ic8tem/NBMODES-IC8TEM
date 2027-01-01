# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · **Português** · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Novidades da 1.19.0

### Descodificação

- **MSK144:** o descodificador do MSHV trabalha agora também em MSK144, ao lado do descodificador do WSJT-X. E ainda: ajuda dos dois indicativos conhecidos (marca «a2»), procura do sinal fraco por baixo do forte e correção de erros mais profunda. Tudo se junta ao que já se descodificava.
- **FSK441:** uma linha «(N)» inteira com os dois indicativos certos faz avançar o QSO. As linhas sem nada de reconhecível ficam a cinzento. **Não lidos: N** guarda os últimos 20 pings que não foram lidos: com um clique tenta-se de novo.
- **FT8, mais sinais fracos:** mais passagens na fase tardia, as mais pesadas só nos PC rápidos. Os sinais no limite ficam a cinzento com «?»: não iniciam nenhuma resposta automática e não vão para o PSK Reporter.
- **FT8, dB como no WSJT-X:** os relatórios enviados às estações fortes são mais altos do que antes.
- **FT4:** mais uma passagem para os sinais fracos e menos trabalho para o PC. O motor sensível está sempre ligado e não há nada para escolher.
- **QO-100 e satélites:** com a **Recuperação de deriva** ligada recuperam-se os sinais FT8 que deslizam em frequência, a partir de 144 MHz. Desligada por omissão, só para PC rápidos.
- **Q65:** vê-se quantos períodos estão somados na média. Em EME um aviso chega 10, 3 e 1 minuto antes do fim da janela lunar comum.
- **Até que ponto uma linha é segura:** deixe o rato parado sobre uma linha FT8 ou FT4 e a dica diz «segura», «boa» ou «no limite».

### Segurança na transmissão

- **Guarda do PTT** (Windows): um pequeno programa à parte solta o PTT se o NBMODES for abaixo ou for fechado à força.
- **TX sem o operador:** interrompe-se ao fim dos minutos que escolher. Desligado por omissão, em Definições › Geral.
- **Descodificador que não volta a arrancar:** o NBMODES fica aberto, interrompe a TX e tenta de novo após 5, 15 e 60 segundos. Em MSK144 pode continuar a transmitir.
- **Multi Answer** está sempre desligado quando o NBMODES arranca.
- **Fecho durante um QSO:** pode escolher **Fechar no fim do QSO**.
- **Hound:** os minutos de chamada definem-se nas Definições.

### Janelas

- **Menu sempre à vista** (IK0NHT, Pierluigi): a caixa que o ocultava já não existe.
- **Estações já trabalhadas riscadas em todas as mensagens** (IZ8EDJ, Oreste), não só em CQ e 73.
- **Aviso «está a chamá-lo»** (IZ0BTV, Simone): com «CQ: Nenhum» fica no ecrã enquanto alguém o chamar. Se houver vários avisos, aparecem à vez.
- **Dois temas de alto contraste**, preto e branco, e temas escuros mais legíveis.
- **Ctrl e a roda do rato** mudam o tamanho das descodificações. As linhas alternadas estão no menu Ver.
- **Escuta dupla** (IK0NHT): «[S]» marca as linhas ouvidas só pelo SDR. A escuta de banda larga chega também aos 160 e 80 metros.

### Log, rede e ficheiros

- **eQSL, QRZ e Club Log:** sem rede os QSO esperam e seguem sozinhos. **Não enviados**, na janela Log, diz quais faltam e porquê. Depois de uma correção o NBMODES pergunta se quer enviar o QSO de novo.
- **Palavra-passe do eQSL** no porta-chaves do sistema, já não em texto simples. Se voltar a uma versão mais antiga, terá de a escrever de novo.
- **Estados dos EUA por banda:** uma tabela dos estados trabalhados e confirmados, no menu da janela Log.
- **JTAlert e GridTracker** recebem também as linhas ocultadas pelos filtros. Outro programa já não pode fechar o NBMODES.
- **KiwiSDR:** o que ele ouve já não vai para o PSK Reporter nem para o LiveCQ.
- **Ficheiros WAV guardados:** no máximo 5 GB, ou o tamanho que escolher. Da primeira vez chega um aviso três dias antes de se apagar seja o que for.
- **Últimos 10 minutos de áudio** para descodificar de novo. Desligado por omissão.
- **Definições danificadas:** o NBMODES repõe sozinho a cópia de um dia anterior e avisa.
- **Configurações do WSJT-X** que se podem importar como perfis completos.

### Mais leve

- Os motores do MSHV ocupam menos 71-78 MB de memória, e o registo é escrito no disco muito menos vezes.

Estas funções foram testadas num PC, ainda não no ar. Se as usar, diga-nos como correu.

---

## Novidades da 1.18.0

### QSO e descodificação

- **Multi Answer, TX que ficava desligada** (IZ0BTV, Simone): o NBMODES volta agora sozinho ao CQ, também quando a outra estação não recebe o seu RR73 e repete o relatório. O registo diz porque é que a TX se desligou. O RR73 é enviado de novo logo a seguir, também com «CQ:» desligado.
- **Multi Answer com vários slots** (IW0QOX, Andrea): as estações que já fecharam o QSO recebem 73, não outro RR73.
- **Localizador duvidoso:** em FT8 e FT4 uma marca «⚠» assinala um localizador longe do país do indicativo. A linha mantém-se, mas não conta como quadrícula nova.
- **Indicativo e locator sem CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» já não aparece como Japão; o país é o do indicativo.
- **Duplo clique no 73 de um indicativo composto** (IZ7NLJ): numa linha como «IU5SEY/7 \<E21EIC\> 73» chama-se agora E21EIC. Antes ficava o DX anterior, que recebia o 73.
- **MSK144:** mais uma tentativa nos pings em que a fase do sinal se desloca. Junta-se ao descodificador anterior sem o alterar.
- **FSK441, segundo descodificador (N):** está agora ligado por omissão, e liga-se uma vez também para quem atualiza. Se o desligar, fica desligado.
- **FT8, menos relatórios errados:** desapareceram os que o descodificador trazia do período anterior.
- **Aviso Hound:** uma mensagem avisa se o Hound ou o SuperHound está ligado na frequência de chamada normal de FT8.

### Janelas

- **Janelas que se adaptam melhor:** com o mesmo tamanho o aspeto é sempre o mesmo, e os botões encolhem em vez de saírem da margem.
- **Os mesmos comandos em todas as vistas.** Os de um só modo aparecem apenas nesse modo.
- **Contador de QSO e quadrículas** para o modo em uso.
- **Janela Log ordenada por data e hora** (IC8FAX).
- **Cor em todas as linhas** (IK3BNO, Emiliano): ligada de origem, e uma vez também para quem atualiza.
- **Cascata com a escala em cima** (IC8AIK, Mario): opcional, no botão de linhas e hora do espectro.
- **Temas escuros:** o verde de «já trabalhado» é mais escuro e o texto lê-se.
- **Indicativos entre \< \> mais pequenos** (IZ7NLJ): uma opção do menu Ver, desligada por omissão. As linhas compridas ocupam menos espaço e o país lê-se melhor.
- **Lista de frequências** (IZ7NLJ): em Definições › Geral escolhem-se o tipo de letra e o alinhamento. A página Frequências tem três separadores internos e os filtros Banda e Modo, e lê-se mesmo a 1024x768.
- **Vista JTDX** (IZ7NLJ): a barra entre as duas janelas de descodificações pode ser arrastada mais para a direita.

### Rádio e SDR

- **Clique no modo** (IK0NHT, Pierluigi): devolve o rádio ao modo de dados se outro programa o deixou em LSB ou CW.
- **IC-7610 como SDR** (IK0XBX): uma única entrada, «IC-7610 (automático)», encontra sozinha o caminho certo.
- **KiwiSDR e SDR em rede:** cole o endereço da página web; ficam guardados os últimos recetores usados e os favoritos.
- **MAP65 e QMAP com mais recetores:** RTL-SDR, Airspy, HackRF, SoapySDR e HPSDR, também com duas antenas. O Linrad funciona como antes. Seguem o rádio mesmo com o SDR na sua saída de FI.
- **Banda larga em separadores** (IK0NHT): HF e 50 MHz, VHF com transverter, MAP65 e QMAP, cada um com os seus canais.
- **MSKMAP, experimental:** um programa à parte que descodifica MSK144 em toda a largura do SDR. Com um duplo clique numa estação o NBMODES vai para lá com o indicativo já preenchido; a TX é o utilizador que a liga.
- **Perfis** (DK5EW): o indicativo e o localizador já vêm preenchidos, e um botão cria o perfil para outro rádio. **Transformar em perfil para um rádio…** dá rádio e áudio próprios a um perfil que só mudava o indicativo.

### Rede e log

- **LiveCQ de N6NU:** pode enviar as suas descodificações e ler as dos outros. Desligado por omissão.
- **DX cluster** (IC8FAX): tipo de letra à escolha, definições na mesma janela, spot automático de cada QSO (desligado por omissão).
- **LoTW** (DD0VF, Steffen): uma data final à escolha, e as opções também se abrem a partir dos Filtros.
- **QRZ e Club Log** (IU8MHG, Gianni): os espaços copiados com a chave são removidos, e a chave pode voltar a ser escrita a partir do menu.
- **Importar QSO do Log4OM e do CQRLOG:** frequência, dia e hora certos. Quem já tinha importado do CQRLOG ou de outro registo SQLite deve apagar esses QSO antes de voltar a importar, senão ficam em duplicado.
- **Estado dos EUA mais exato:** quando uma quadrícula abrange vários estados usa-se o locator de CALL3, e o estado vai também para o log. **Completar os estados dos EUA em falta…**, no menu da janela Log, completa os QSO antigos: primeiro mostra os números e pergunta.
- **Ficheiros WAV guardados** também durante só **1 dia**: Ficheiro › Guardar › Manter os ficheiros WAV guardados.

### Mais leve

- A gravação de CALL3.TXT de hora a hora passa de cerca de 3,5 para 0,3 segundos. O painel de comandos já não é medido de novo a cada início e fim de TX. Fora de FT8 e FT4 são libertados cerca de 50 MB.

Estas funções foram testadas num PC, ainda não no ar. Se as usar, diga-nos como correu.
