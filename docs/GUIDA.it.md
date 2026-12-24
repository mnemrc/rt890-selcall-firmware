# Guida all'uso

Tra parentesi c'è il nome della voce nella versione inglese. "Lungo" vuol dire tenere premuto.

| Principale | Ricezione | Menu | Chiamata |
|---|---|---|---|
| ![Schermata principale](images/it/main.png) | ![Ricezione](images/it/rx.png) | ![Menu](images/it/menu.png) | ![Chiamata](images/it/call.png) |

## Primi passi

| Per | Fai |
|---|---|
| Passare da frequenza a canale e viceversa | **#** |
| Andare a un canale | 3 cifre, per esempio `001`; con meno cifre conferma con **MENU** |
| Andare a una frequenza | scrivila e conferma con **MENU** |
| Passare dalla riga sopra a quella sotto | **EXIT** |
| Successivo, precedente | **SU**, **GIÙ** |
| Aprire il menu | **MENU**; con 2 cifre salti a una voce |

L'etichetta **MAIN** indica la riga in uso. La frequenza dell'altra è attenuata.

## Leggere lo schermo

- **A sinistra**: `FM`, `AM`, `LSB` o `USB`; `RX` o `TX` quando la radio è attiva.
- **Cifre da 1 a 8**: le liste di scansione a cui appartiene il canale.
- **A destra**: canale, tono, potenza (`H` alta, `L` bassa), banda (`W` larga, `N` stretta).
- **In ricezione**: barra del segnale e livello in dBm.
- **Un cerchio sbarrato al posto di H o L**: la trasmissione è bloccata.

## Tasti predefiniti

Valgono per una radio senza tasti già salvati. Se arrivi da un altro firmware possono restare quelli vecchi.
Si cambiano dal menu (**Tasto 0 lungo** e seguenti) o si ripristinano con **Reset tasti** (Reset Keys).

| Tasto | Pressione lunga |
|---|---|
| 0 | Radio FM |
| 1 | Scansione |
| 2 | AM fix |
| 3 | VOX |
| 4 | Potenza TX |
| 5 | Squelch |
| 6 | Doppio ascolto |
| 7 | Luce schermo |
| 8 | Passo di frequenza |
| 9 | Canale predefinito |
| * | Mostra la frequenza TX |
| # | Blocco tasti |
| MENU | Invio DTMF |
| EXIT | Una o due righe |

| Tasto laterale | Breve | Lungo |
|---|---|---|
| 1 | Monitor | Rilevatore di frequenza |
| 2 | Roger beep | Torcia |

**Spettro** (Spectrum) e **Chiamate** (Call List) non hanno un tasto: assegnalo dal menu.

## All'accensione

| Tieni premuto | Effetto |
|---|---|
| I due tasti laterali | Modalità flash |
| Laterale 1 + # | Attiva o toglie il blocco trasmissione: la radio ascolta soltanto |
| Laterale 2 + # | Attiva o toglie i limiti di banda |

## Selettive

Ogni radio ha un codice di 3 cifre. La chiamata suona solo sulla radio a cui è diretta.

### Configurazione

1. Scrivi il codice di questa radio, per esempio `101`, nel **contatto DTMF 16** con [CHIRP](https://chirpmyradio.com) e
   il driver in [tools/chirp](../tools/chirp). Se è vuoto, le selettive sono spente.
2. Lascia **Modo DTMF** (DTMF Mode) spento, altrimenti la radio manda un contatto a ogni PTT.
3. Lascia vuoti i codici kill e stun: chi li trasmette può bloccare la radio.
4. Spegni e riaccendi.
5. Assegna **Chiamate** a un tasto.

I nomi dei codici da 101 in poi sono in [selcall_names.h](../helper/selcall_names.h), massimo 8 caratteri. Per cambiarli
bisogna ricompilare. Un codice senza nome appare come numero.

### Chiamare

Apri l'invio DTMF (di base **MENU** lungo), scrivi il codice e premi PTT. La radio aggiunge il proprio: `102` parte
come `102*101`. Con `000` chiami tutti. Se il codice è impostato, ogni invio di 3 cifre diventa una chiamata.

### Mandare uno stato

Scrivi il codice, **\***, un numero da 1 a 9 e premi PTT: `102*5` parte come `102*101*5`. Il testo appare prima
dell'invio, e sull'altra radio insieme al tuo nome. `000*5` lo manda a tutti.

| N. | Testo | N. | Testo | N. | Testo |
|---|---|---|---|---|---|
| 1 | OK ricevuto | 4 | Arrivato | 7 | Sto rientrando |
| 2 | Richiamami | 5 | In ritardo | 8 | Serve aiuto |
| 3 | Sto arrivando | 6 | In pausa | 9 | Dove sei? |

Via radio passa solo il numero, quindi tutte le radio devono avere la stessa lista. I testi sono in
[selcall_status.h](../helper/selcall_status.h), massimo 14 caratteri. Per cambiarli bisogna ricompilare. Le radio con la versione 0.1.0
mostrano una chiamata normale.

### Chi usa la radio

L'ultima voce del menu, **Chi sono**, sceglie la persona dalla rubrica: la radio prende il suo codice, lo salva nel contatto DTMF 16 e lo
ricorda anche da spenta. Gli altri vedono il nome di chi ha in mano la radio. Due radio non devono usare la stessa voce. In
`selcall_names.h`, `""` salta un codice.

### Stati con un tasto

Non è nei file già pronti: compila con `make SELCALL_STATUS_CHANNELS=6 ENABLE_SPECTRUM_PRESETS=0` per usare i canali da 1 a 6, o un altro numero.

Su quei canali, premendo breve da **1** a **9** vedi lo stato. Ripremi lo stesso tasto entro 5 secondi per inviarlo a tutti, senza PTT.
Qualsiasi altro tasto annulla. Per scrivere lì un numero di
canale premi prima **0**, poi le tre cifre. Se il canale è occupato non parte nulla e senti un beep basso. Il blocco tasti
evita gli invii per sbaglio.

In questa versione la barra in alto mostra su ogni canale il codice e il nome della radio, al posto delle icone di roger beep e doppio
ascolto. Su quei canali mostra anche l'ultimo stato inviato (prima del primo, il nome della lista di stati in verde), al posto di VOX e tensione.

Con una sola frequenza sullo schermo, su quei canali la metà libera elenca le ultime due radio sentite: nome, ultimo stato e da quanto
tempo. Conosce solo le radio che hanno chiamato o inviato uno stato da quando è accesa: una radio accesa ma muta non compare. Finché le
radio sentite sono meno di due, e sempre sugli altri canali, mostra cosa è arrivato su questa frequenza:

- `TONO`: il tono del canale, o quello dell'ultimo segnale se compilata con `ENABLE_HEARD_TONE=1`, e da quanto è arrivato l'ultimo segnale.
- `DTMF`: le ultime cifre ricevute. Finché non ne arrivano, `SEGNALI`: quanti, e il più forte in dBm.

Si possono aggiungere una seconda e una terza lista di nove stati in `selcall_status.h`, con i nomi in `selcall_lists.h`. Su quei canali **\*** passa da una
lista all'altra, e il nome di quella in uso prende il posto delle liste di scansione sotto la frequenza. La seconda si trasmette come `000#5` invece di `000*5`, la terza come `000A5`, così chi riceve vede sempre il testo giusto.

### Ricevere

La radio suona quando chi chiama rilascia il PTT, anche con il beep tasti spento, e mostra chi è per 10 secondi.
Poi il codice resta in verde nella barra in alto, al posto dell'icona VOX, finché non apri **Chiamate** o trasmetti.
**Chiamate** mostra le ultime 8: premi ancora per andare indietro. La lista si azzera allo spegnimento.

Senza le [conferme](#conferme), se si perde una cifra si perde la chiamata e nessuno lo sa. Se manca la prima cifra, alza **Ritardo DTMF**.

### Conferme

Non sono nei file già pronti: compila con `make SELCALL_STATUS_CHANNELS=6 ENABLE_SELCALL_ACK=1 ENABLE_SPECTRUM_PRESETS=0 ENABLE_FM_RADIO=0`.

La radio che riceve uno stato su un canale degli stati lo conferma. Chi l'ha mandato vede **Ricevuto da:** con al massimo quattro nomi, e
lo stato nella barra in alto diventa verde. Se nessuno conferma entro pochi secondi di canale libero, compare **Nessuna risposta**.

- **La radio trasmette da sola**, per circa due secondi, a microfono spento, anche con i tasti bloccati. Il blocco trasmissione lo impedisce.
- Vuol dire che la radio ha ricevuto lo stato, non che qualcuno l'ha letto.
- Le radio rispondono nell'ordine della rubrica e aspettano se il canale è occupato. Due radio che non si sentono fra loro possono
  rispondere insieme, e le due conferme possono perdersi.
- Ogni radio deve avere la propria voce in rubrica, e la rubrica deve essere uguale su tutte.
- Non confermano: le chiamate senza stato, gli stati sentiti su altri canali e le radio lasciate nel menu.

Altre radio possono confermare lo stato 5 della radio 101 trasmettendo `101#102*5`, o `101#102#5` e `101#102A5` per la seconda e la terza lista.

### Stato di allarme

Non è nei file già pronti: compila con `make SELCALL_ALARM_STATUS=8` per usare lo stato 8, "Serve aiuto", o un altro numero.

Sulle radio che lo ricevono suona una sirena finché non si preme un tasto qualsiasi, anche con i tasti bloccati. Quel tasto non fa
altro. Anche il PTT la ferma, e trasmette. La sirena tace mentre qualcuno parla, e il nome di chi chiama è in rosso. Parte dalla schermata
principale: una radio lasciata nel menu la suona quando si esce dal menu.

### Un roger beep per ogni radio

Non è nei file già pronti: compila con `make ENABLE_SELCALL_ROGER=1`. Il **Roger beep** 1 diventa una melodia di sei note veloci
ricavata dal codice della radio, così si riconosce chi ha appena parlato. Le note cadono a metà fra quelle ZVEI, per non
attivare le vere selettive.

## Trovare una frequenza o un subtono

Apri **Rileva freq** (Freq Detect) e trasmetti da vicino. **#** passa da VHF a UHF.

Per il subtono del canale in uso premi **\*** nel rilevatore. Il codice CTCSS o DCS appare mentre qualcuno trasmette.
Per ascoltare non serve: senza tono RX si sente tutto.

Se compilata con `make ENABLE_HEARD_TONE=1`, la radio cerca il subtono anche durante la ricezione normale. Sui canali FM senza tono RX,
dopo circa un secondo di segnale, il codice compare in verde al posto di `OFF` e ci resta fino al segnale successivo. Lo mostra soltanto:
per trasmettere con quel tono, impostalo dal menu. Lo stesso codice DCS può avere due nomi, come `D023N` e `D047I`: compare quello con `N`.

Serve anche a riconoscere le radio: dai a ciascuna un proprio tono CTCSS in trasmissione e un nome di cinque lettere in
`helper/tone_names.h`, e al posto del tono compare il nome. Il canale non deve avere un tono RX, quindi si sentono anche tutti gli altri.
Chi usa lo stesso tono prende lo stesso nome.

## Spettro

| Tasto | Effetto |
|---|---|
| SU, GIÙ | Sposta il centro, o la frequenza se è in pausa |
| 1 | Numero di passi |
| 2, 5 | Banda successiva, precedente |
| 3 | Modulazione |
| 4 | Ampiezza del passo |
| 6, 9 | Soglia squelch su, giù |
| 7 | Pausa su una frequenza |
| 8 | Tipo di visualizzazione |
| 0 | Filtro |
| * | Ritardo di scansione |
| # | Stretta o larga |
| MENU | Vai a quella frequenza |
| EXIT | Esci |

## Se qualcosa non va

| Problema | Prova |
|---|---|
| Scrivendo un numero compare una frequenza | Premi **#** per passare ai canali |
| Non trasmette | C'è un cerchio sbarrato? Togli il blocco trasmissione |
| Gli aerei si sentono distorti | Metti **Modulazione** su `AM` |
| Non si accende | Entra in modalità flash e riscrivi il firmware |
