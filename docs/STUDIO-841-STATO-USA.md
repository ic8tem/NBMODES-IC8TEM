# Voce 841: quale stato USA è il più corretto (30/12/2026)

IC8TEM: «serve pure fare la valutazione del più corretto stato usa verificando dal database call3 e/o dall'assegnazione dei quadrati».

Solo misure su copie dei registri: nessuna modifica al programma.

## Come decide oggi NBMODES
Dal quadrato a 4 caratteri della riga (`AD1CCty::findState`). Su 696 quadrati della tabella di JTDX, 166 stanno in più stati e danno un nome
doppio («OH-PA»). Con un nome doppio Caccia e campo STATE del log non fanno niente (`sureUsState`), mentre il colore «stato nuovo» lo cerca
così com'è, e può accendersi per uno stato già lavorato.

## Quanto è giusto ogni metodo
Metro: 7.762 nominativi USA con stato confermato LoTW nel log, solo QSO prima del 27/11/2026 (nessuno stato scritto da NBMODES).

| Caso | Giusti |
|---|---|
| Quadrato in un solo stato | 3.380 su 3.438, 98,3% |
| Più stati, CALL3 a 6 caratteri nello stesso quadrato | 3.420 su 3.496, **97,8%** |
| Gli stessi, scegliendo lo stato più esteso del quadrato | 65,2% |
| Più stati, senza CALL3 utile, stato più esteso | circa 64%: non basta, resta ambiguo |

## Effetto sulle decodifiche (ALL.TXT fino al 29/12)
100.251 righe USA, 52.260 con locatore:
- stato certo: da 17.129 (33%) a 48.165 (**92%**); 31.036 righe risolte da CALL3;
- ambigue: da 34.808 a 3.772 + 287 con CALL3 in un altro quadrato (8%);
- 36 in quadrati fuori dalla tabella;
- colore «stato nuovo» in banda: 2.981 righe oggi, di cui almeno 1.977 falsi allarmi (nominativi con stato noto). Con la regola nuova 0 falsi, ma in
  questo log gli stati sono già lavorati quasi ovunque: non dice quanti stati nuovi veri si perderebbero.
- 42.269 righe senza locatore (rapporti, RR73) avrebbero uno stato da CALL3: solo probabile, la stazione può essere in portatile.

## Errore trovato nella tabella
DM53 e DM54 danno «AZ-NW»: NW non esiste, è NM (New Mexico).

## Regola proposta
1. Quadrato in un solo stato: quello.
2. Più stati e CALL3 a 6 caratteri nello stesso quadrato: lo stato di CALL3.
3. Altrimenti ambiguo: si mostra «OH-PA», e lo stato è nuovo solo se nessuno di quelli elencati è già lavorato.
4. Per gli stati già lavorati vale prima il campo STATE del log, che oggi `state_worked` non legge.
5. NW diventa NM.

## Dove potrei sbagliare
- Il metro è un log solo, italiano, e la LoTW dà lo stato della stazione al momento del QSO: chi si è trasferito conta come errore.
- CALL3 può avere il locatore di casa di chi trasmette in portatile dentro lo stesso quadrato.
- Costo non misurato: una ricerca in più nell'indice di CALL3, già in memoria, per le sole righe USA con quadrato in più stati.

**Aggiunta.** Rileggendo la tabella è uscito un secondo errore: il quadrato EN90 dava «WA» (Washington) al posto di «WV» (West Virginia). Corretto con DM53 e DM54.
