<!-- Voce 454 (16/12): da copiare nelle note della prossima versione (italiano e inglese). -->

### Aggiornamenti

- **Chi ha la 1.9.0 o la 1.10.0 installa questa versione una volta a mano** con l'installatore qui sotto (64 bit o
  32 bit, come quello che aveva). Il pacchetto di aggiornamento ha un nome nuovo (`.nbmpkg2`) che le versioni vecchie
  non vedono: così la versione a 32 bit non prende più quello a 64 bit, che la rendeva inutilizzabile. Dopo, gli
  aggiornamenti tornano automatici.
- NBMODES scarica e verifica (SHA-256) la versione nuova da solo, poi chiede **«Installo ora?»**, mai durante la
  trasmissione. Con «Più tardi» lo richiede al prossimo avvio.
- Controllo all'avvio, al massimo una volta al giorno, solo sulle versioni ufficiali.
- **Nessun token GitHub serve**: il campo che lo chiedeva era un resto delle versioni di prova. Un token salvato in
  passato viene tolto dal portachiavi; se ne avevi creato uno su github.com, revocalo da lì.
- C'è anche il pacchetto di aggiornamento a 32 bit.

### Updates (English)

- **If you have 1.9.0 or 1.10.0, install this version once by hand** with the installer below (64-bit or 32-bit, like
  the one you had). The update package has a new name (`.nbmpkg2`) that the old versions do not see: this way the
  32-bit version no longer takes the 64-bit package, which made it unusable. After that, updates are automatic again.
- NBMODES downloads and verifies (SHA-256) the new version by itself, then asks **"Install now?"**, never while
  transmitting. With "Later" it asks again at the next start.
- Check at start-up, at most once a day, official versions only.
- **No GitHub token is needed**: the field asking for it was left over from the test versions. A token saved in the
  past is removed from the keychain; if you had created one on github.com, revoke it there.
- There is now a 32-bit update package too.
