# Come funziona `proj-3D-differenze` (Git Worktree rispetto alla base del laboratorio)

Questa cartella (`proj-3D-differenze`) è un **`git worktree`** collegato allo stesso repository di `proj-3D/`, pensato per vedere in VS Code **tutte le differenze tra il progetto finale e la base iniziale del laboratorio**.

---

## 1. Struttura Git attuale
Verificabile con `git worktree list` dentro `proj-3D`:
- **`proj-3D`** → branch `main` (tutta la cronologia completa dei commit fino a `3246426`).
- **`proj-3D-differenze`** → branch `studio-differenze` (file `.git` che punta a `proj-3D/.git/worktrees/proj-3D-differenze`).

Sul branch `studio-differenze`:
- **`0a174fb`** (`feat: initial 3D base from lab01dic/lab03dic with ImGui asset selector`): è il **commit base** del laboratorio (il punto di partenza della prof).
- **`0c3b0b2`** (`docs: add line-by-line Italian comments and oral exam guides to all headers and sources`): contiene la versione completa del progetto sopra `0a174fb`.

---

## 2. Comandi usati per crearlo da zero
Partendo da dentro `proj-3D`:

```bash
# 1. Crea una nuova cartella collegata allo stesso repo Git,
#    posizionando HEAD esattamente sul commit base della prof (0a174fb)
git worktree add -b studio-differenze ../proj-3D-differenze 0a174fb
```

Dopodiché, copiando dentro `proj-3D-differenze/` i file aggiornati di `proj-3D/` (senza sovrascrivere `.git` e senza copiare `build/`):
- **Prima del commit (`git status`):** VS Code mostra in verde/blu/rosso nel pannello **Source Control** ogni singolo file e ogni singola riga cambiata rispetto a `0a174fb`.
- **Dopo il commit (`0c3b0b2`):** puoi comunque confrontare tutto rispetto alla base con:
  ```bash
  git diff 0a174fb
  ```
  oppure riportare tutte le differenze nello stato *Unstaged* (per rivederle una ad una nella sidebar di VS Code) con:
  ```bash
  git reset 0a174fb
  ```
  *(Nota: `git reset <commit>` senza `--hard` NON tocca i file su disco, sposta solo il puntatore `HEAD` indietro a `0a174fb` così tutte le modifiche riappaiono come differenze in VS Code).*

---

## 3. Come sincronizzare futuri aggiornamenti da `proj-3D`
Se modifichi altri file in `proj-3D` e vuoi portarli qui:

```bash
rsync -av --delete \
  --exclude='.git' \
  --exclude='build' \
  /Users/ariannapalmucci/Desktop/cg-project/proj-3D/ \
  /Users/ariannapalmucci/Desktop/cg-project/proj-3D-differenze/
```

E per eliminare il worktree in futuro (se non ti serve più):
```bash
git -C /Users/ariannapalmucci/Desktop/cg-project/proj-3D worktree remove ../proj-3D-differenze
git -C /Users/ariannapalmucci/Desktop/cg-project/proj-3D branch -D studio-differenze
```
