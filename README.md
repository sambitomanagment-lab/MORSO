# MORSO

Visualizer VST3 / AU / Standalone: l'audio del canale (o del master) diventa liquido 3D: mercurio, ferrofluido, vetro, gorghi. L'audio passa intatto.

## Installare

Con GitHub: carica questa cartella in un repository, apri **Actions**, aspetta la build e scarica lo zip del tuo sistema.

- **Windows**: copia `MORSO.vst3` in `C:\Program Files\Common Files\VST3`
- **Mac**: `MORSO.vst3` in `/Library/Audio/Plug-Ins/VST3`, `MORSO.component` in `/Library/Audio/Plug-Ins/Components`. Non è firmato da Apple, quindi poi nel Terminale:
  `sudo xattr -cr /Library/Audio/Plug-Ins/VST3/MORSO.vst3 /Library/Audio/Plug-Ins/Components/MORSO.component`

Sul computer, con CMake e un compilatore C++:

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

## Usare

1. Metti MORSO su un canale, un gruppo o il master. Ogni istanza reagisce solo a quello che le passa dentro.
2. Scegli una scena, poi clicca un pannello nel video per cambiarne forma, materiale, colore e cosa ascolta (Tutto, Bassi, Medi, Alti).
3. **Rec**, poi Play nella DAW. Quando fermi, **Crea video**: esce un `.mov` con l'audio, in HD o 4K, fino a 120 fps. Il video si calcola dopo la registrazione, quindi non perde fotogrammi.

Tutti i comandi visivi sono automatizzabili. Il file è grande (circa 20-25 MB al secondo in HD a 30 fps) perché è pensato per il montaggio: CapCut, Premiere e DaVinci lo convertono in MP4.

**Cinema** media otto istanti per fotogramma: motion blur e bordi puliti, ma il render è otto volte più lento. **Veloce** serve per le prove.

## Modificare

- `shaders/`: le dieci forme, la simulazione e i materiali (`common.glsl`). Per aggiungerne uno crea il file e aggiungi una riga in `core.json`, sezione `modules`.
- `core.json`: scene, colori, formati, nomi dei comandi.
- `web/`: anteprima nel browser, stessi shader. `python3 web/build.py` la ricostruisce.
- `test/`: prova completa (`-DMORSO_TESTS=ON`).

## Licenze

JUCE 8 è usabile gratis sotto AGPLv3 oppure con la licenza JUCE Starter: controlla le condizioni su juce.com prima di vendere il plugin. Font Anybody: SIL OFL, vedi `assets/OFL.txt`.
