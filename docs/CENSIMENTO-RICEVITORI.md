# Censimento degli apparecchi che possono fare da canale secondario (S8)

Richiesta di IC8TEM del 29/11/2026: con l'aggiunta degli SDR va fatto il censimento degli apparecchi
(soprattutto solo ricezione) che possono contribuire come canali secondari: doppio ascolto (secondo
canale, popup 7 S/R/S+R), ascolto a banda larga HF (T2), più display MS.

Come si usa in NBMODES: ogni apparecchio è un "motore I/Q" (Audio/NbmSdrInput). Dallo stesso flusso
I/Q il canalizzatore ricava uno o più canali audio a 12/48 kHz: la ricezione principale, il secondo
canale (es. FSK441 a 144,370), i canali a banda larga (T2). La TX resta sempre sulla radio.

Vincolo importante trovato il 29/11: le DLL ExtIO per HDSDR sono quasi tutte **a 32 bit**
(hdsdr.de: "32Bit [x86] only") e NBMODES per Windows è **a 64 bit**, quindi non può caricarle.
Per queste c'è dal 22/12 il programma ponte a 32 bit `nbm-extio32.exe` (S8b, voce 565), oppure la libreria nativa a 64 bit.

Legenda strada: **N** motore nativo in NBMODES · **S** tramite SoapySDR (S3) · **L** libreria
diretta (S4) · **R** protocollo di rete (S6/S7) · **P** ponte ExtIO a 32 bit (S8b) · **T** TCI.
Stato: FATTO = nella rc4b o in nbm-base; DA FARE = previsto; DA VERIFICARE = dati da controllare
su apparecchio o documentazione.

## Apparecchi della stazione IC8TEM

| Apparecchio | I/Q | Frequenze | Strada | Stato | Note |
|---|---|---|---|---|---|
| SDRplay RSP1 (sull'uscita RX del transverter 144→28) | fino a ~8 MHz, 12 bit | 1 kHz–2 GHz | N (API SDRplay 3.x a runtime) | FATTO rc4b, da provare | centro 28,350 + offset 116 MHz; doppio ascolto MSK144 144,360 + FSK441 144,370 |
| Icom IC-7610 porta [USB 2] | 1,92 MS/s, 16 bit, banda 1,66 MHz | 0,03–60 MHz | N (FTDI D3XX diretto) | FATTO nbm-base 55f2aa0, da provare | I/Q centrato sul Main; ExtIO Icom a 32 bit: dal ponte della voce 565, da provare |
| Icom IC-7300 | no (solo audio USB) | HF/50/70 | scheda audio | — | come canale secondario solo via audio (seconda istanza audio, da valutare) |
| Icom IC-9700 | no I/Q | 144/432/1296 | scheda audio / LAN audio | — | idem |

## Ricevitori e SDR solo ricezione

| Apparecchio | I/Q | Frequenze | Strada | Stato | Note |
|---|---|---|---|---|---|
| SDRplay RSP1A, RSP1B, RSP2/pro, RSPduo, RSPdx, RSPdx-R2 | fino a 10 MS/s (8 MHz utili), 14 bit | 1 kHz–2 GHz | N | FATTO (stesso motore dell'RSP1) | RSPduo: per ora solo un tuner |
| Icom IC-R8600 | fino a 5,12 MS/s | 10 kHz–3 GHz | N (D3XX come IC-7610) | DA VERIFICARE | stesso tipo di porta "SuperSpeed-FIFO Bridge"; comandi CI-V da confermare |
| Icom IC-7760 | I/Q in uscita | HF/50 | N | DA VERIFICARE | interfaccia da documentare (USB o LAN) |
| Expert Electronics SunSDR2 PRO/DX, ColibriNANO, ColibriDDC (ExpertSDR) | fino a 384 kS/s via TCI | HF/50/144 (secondo modello) | T (TCI I/Q) | FATTO rc4b (provato con server finto) | più ricevitori via TCI: in futuro più canali |
| RTL-SDR V3/V4 (anche HF diretto sulla V4) | ~2,4 MS/s, 8 bit | 0,5–1766 MHz | L (librtlsdr) o S | FATTO voce 813 (29/12), da provare | economico, utile come secondo ascolto VHF; 8 bit = dinamica limitata |
| rtl_tcp (RTL-SDR in rete) | come sopra | come sopra | R | FATTO (S4), da provare | anche remoto |
| Airspy HF+ / Discovery | 768 kS/s (660 kHz utili), 18 bit | 0,5 kHz–31 MHz, 60–260 MHz | L (libairspyhf) o S | FATTO voce 813 (29/12), da provare | ottimo per T2 in HF e per i 144 diretti |
| Airspy R2 / Mini | 10/6 MS/s | 24–1800 MHz | L o S | FATTO voce 813 (29/12), da provare | |
| RX888 / RF103 (sddc) | fino a 64 MS/s, 16 bit | 0–32 MHz diretto | L (libsddc) o P | DA FARE | ideale per T2: tutta la HF in un colpo; CPU alta |
| ELAD FDM-S1 / S2 / S3, FDM-DUO(r) | fino a ~6 MHz | HF (+VHF S2/S3) | P (ExtIO 32 bit) | ponte FATTO (voce 565), da provare con l'apparecchio | esiste libreria nativa? da controllare |
| Perseus (Microtelecom) | 2 MHz | 10 kHz–40 MHz | P | ponte FATTO (voce 565), da provare con l'apparecchio | |
| WiNRADiO G31/G33/G65DDC | fino a 2 MHz | HF | P o API WiNRADiO | DA VERIFICARE | |
| Afedri SDR-Net | fino a 2,5 MS/s | HF/VHF | R (protocollo SDR-IQ in rete) | DA FARE | |
| RFspace SDR-IQ / SDR-14 / NetSDR | fino a 2 MS/s | HF | R / L | DA VERIFICARE | |
| Hermes-Lite 2, ANAN/Apache, Red Pitaya (openHPSDR) | più ricevitori, fino a 384 kS/s ciascuno | HF/50 | R (openHPSDR 1 e 2) | FATTO voce 813 (29/12), da provare | più DDC = più canali secondari senza costo USB |
| KiwiSDR (anche remoti) | 12 kHz per canale (I/Q o audio) | 0–30 MHz | R (websocket) | DA FARE (S7) | ascolto spedizioni da ricevitori lontani |
| HackRF One | fino a 20 MS/s, 8 bit | 1 MHz–6 GHz | S o L | FATTO voce 813 (29/12), da provare | 8 bit |
| LimeSDR, PlutoSDR (ADALM-PLUTO), USRP | fino a decine di MS/s | ampie | S / L (LimeSuite, libiio, UHD) | DA FARE | |
| FUNcube Dongle Pro+ | 192 kS/s (scheda audio USB) | 150 kHz–1,9 GHz | N (I/Q da scheda audio stereo) | FATTO nbm-base (frequenza della FCD da impostare a mano) | è una scheda audio stereo: motore "I/Q da scheda audio" |
| Softrock, FiFi-SDR, SDR con uscita I/Q su scheda audio | 48–192 kS/s | a seconda del kit | N (I/Q da scheda audio stereo) | FATTO nbm-base | stesso motore della riga sopra |
| SDRangel (qualunque sorgente) | come il dispositivo | — | R (API REST, popup 9) | DA FARE dopo 4/12 | |

## Decisione del 29/11 (IC8TEM)

Gli SDR che NBMODES puo' comandare direttamente li serve NBMODES (motori nativi: SDRplay, IC-7610
diretto, TCI I/Q, ExtIO (dalla voce 565 la versione a 64 bit apre anche quelle a 32 bit, col ponte; la versione a 32 bit solo
quelle a 32 bit), file I/Q; poi quelli con libreria a 64 bit e i protocolli di rete).
Tutti gli altri SDR si comandano con SDRangel (API REST, popup 9). Va scritto chiaramente in tutte le
descrizioni e nelle licenze: README (IT/EN), Informazioni su, dialogo Sorgente SDR, note delle versioni.

## SDRangel come ponte (domanda del 29/11)

SDRangel non carica le DLL ExtIO (nell'elenco dei suoi plugin di sorgente non ce n'è uno ExtIO), quindi
non risolve le ExtIO a 32 bit. Però ha plugin nativi per molti apparecchi (RTL-SDR, Airspy, Airspy HF,
HackRF, LimeSDR, PlutoSDR, USRP, BladeRF, Perseus, SDRplay v3, KiwiSDR, Hermes/Metis, FunCube,
SoapySDR...) e un'API REST: comandare SDRangel da NBMODES (popup 9) e ricevere da lui l'I/Q o l'audio
(Remote sink / UDP) dà in un colpo solo tutti quegli apparecchi come canali secondari, su Windows,
Linux e macOS. Restano fuori solo gli apparecchi che hanno soltanto un'ExtIO (es. ELAD, WiNRADiO):
per quelli c'è il ponte a 32 bit (S8b, voce 565). Lo fa anche SparkSDR (cartella ExtIO_32bit separata).

## Priorità proposte

1. Provare sul campo RSP1 e IC-7610 diretto (rc4b e successiva).
2. Motore "I/Q da scheda audio stereo" (FUNcube, Softrock, FiFi): poco lavoro, molti apparecchi.
3. openHPSDR (Hermes-Lite 2) e KiwiSDR: canali secondari via rete, nessun problema di driver.
4. SoapySDR (S3): RTL-SDR, Airspy, HackRF, Lime, Pluto in un colpo solo.
5. ~~Ponte ExtIO a 32 bit (S8b)~~ FATTO il 22/12 (voce 565): resta la prova con ELAD, Perseus, WiNRADiO e le altre ExtIO.
6. RX888 per T2 su tutta la HF.

Ogni riga DA VERIFICARE va controllata su documentazione del costruttore o con l'apparecchio prima
di dichiararla FATTA.
