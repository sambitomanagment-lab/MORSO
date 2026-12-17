# himorso.date

Sito di Morso. Cloudflare pubblica la cartella `public` a ogni aggiornamento del ramo `sito`.
Il codice del plugin sta nel ramo `main` e non c'entra con questo.

## Area partner

- `worker/index.js` controlla i link personali e consegna gli zip. I partner stanno nel database D1 `himorso-partner`.
- Per aggiornare: modificare il sorgente, eseguire `assembla.sh`, caricare sul ramo `sito` e avviare la pubblicazione da Cloudflare.
