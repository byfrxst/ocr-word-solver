# OCR Word Search Solver

![C](https://img.shields.io/badge/C-A8B9CC?style=for-the-badge&logo=c&logoColor=white)
![SDL2](https://img.shields.io/badge/SDL2-1E3A8A?style=for-the-badge)
![Make](https://img.shields.io/badge/Make-427819?style=for-the-badge&logo=gnu-make&logoColor=white)
![License](https://img.shields.io/badge/License-MIT-blue.svg?style=for-the-badge)

An end-to-end **Optical Character Recognition (OCR) Word Search Solver** written in **C** using **SDL2**. Built as part of the **[EPITA](https://www.epita.fr/en/)** 2nd year engineering curriculum, this application takes an image of a word search puzzle (even tilted or noisy), preprocesses it, extracts the grid and word list, recognizes the characters via a neural network built from scratch, and highlights the solved words directly through an interactive graphical user interface.

---

## Features

- **Image Preprocessing Pipeline:** Weighted grayscale conversion, selective $3 \times 3$ median filtering (`CLEAN`), histogram contrast stretching, automatic Otsu binarization, and projection-based auto-deskewing (`-30°` to `+30°`, refined to `0.1°`).
- **Grid & Word Detection:** Two-strategy layout segmentation (connected components + grid lines, with a center-alignment fallback for faint borders) extracting the letter grid, word list, and individual character bounding boxes.
- **Custom Neural Network (OCR):** Multi-layer perceptron (`{256, 64, 26}`) implemented from scratch in C with sigmoid activation, Fisher–Yates shuffling, and backpropagation, trained on `LetterLab-Lite` (51,473 PNG images, **99.67%** final test accuracy).
- **Word Search Solver with Fuzzy Matching:** 8-direction search algorithm (`solver.c`) with strict bounds checking and progressive visual-confusion tolerance (`O/Q/0`, `I/L/1`, `M/N`, etc.) using a length-proportional error budget ($\lfloor L / 4 \rfloor$).
- **Zero-Disk In-Memory Pipeline:** `pipeline.c` connects preprocessing, segmentation, MLP inference, and word solving entirely in RAM without temporary files.
- **Interactive Graphical Interface (SDL2):** Self-contained UI (`gui.c`) with an embedded $5 \times 7$ bitmap font (no `SDL2_ttf` dependency), drag-and-drop image loading, manual/auto rotation, step-by-step view toggles (`ORIG`, `GRAY`, `BIN`, `DET`), clickable word highlighting, and PNG export (`SAVE`).

---

## Architecture

The project is organized into a modular pipeline orchestrated in memory by `pipeline.c`:

```text
Input Image (SDL_Surface)
   │
   ▼
[1. Preprocessing] ──► Grayscale, CLEAN (median/contrast), Otsu & rotation
   │
   ▼
[2. Segmentation]  ──► Layout extraction (grid, word list & letter boxes)
   │
   ▼
[3. OCR Engine]    ──► 16x16 normalization & MLP classification (A–Z)
   │
   ▼
[4. Solver]        ──► 8-direction exact + fuzzy search on SolvedData
   │
   ▼
[5. SDL2 GUI]      ──► Interactive rendering, highlight & PNG export
```

---

## Prerequisites

- **GCC** (compiled strictly with `-Wall -Wextra -Werror -pedantic -g3 -Wvla`)
- **GNU Make**
- **SDL2** and **SDL2_image** development libraries *(no `SDL2_ttf` required — the GUI uses an embedded bitmap font)*

On Debian / Ubuntu / WSL:
```bash
sudo apt update
sudo apt install build-essential libsdl2-dev libsdl2-image-dev
```

---

## Build & Usage

### 1. Clone the repository
```bash
git clone git@github.com:byfrxst/ocr-word-solver.git
cd ocr-word-solver
```

### 2. Compile
The `Makefile` builds four independent executables while isolating SDL2 flags from the standalone CLI solver:
```bash
make
```

Generated binaries:
- `./app` — Full interactive SDL2 graphical application
- `./solver` — Standalone pure-C CLI word search solver (no SDL2 dependency)
- `./ocr` — Standalone preprocessing and segmentation tool
- `./network` — Standalone MLP training and evaluation tool

### 3. Run the GUI (`./app`)
```bash
./app images/level_1_image_1.png letters_16x16.weights
```
*(You can also launch `./app` without arguments and drag-and-drop an image onto the window; weights default to `letters_16x16.weights` if present.)*

**GUI Controls:**
- **`-5` / `-1` / `+1` / `+5` / `RST` / `AUTO`:** Manual or automatic image rotation (always computed from the unmodified source image).
- **`ORIG` / `GRAY` / `BIN` / `DET`:** Inspect each stage of the image processing and segmentation pipeline.
- **`CLEAN`:** Toggle selective median filtering and contrast stretching for noisy images.
- **`RUN SOLVER`:** Execute the full OCR + MLP + solver pipeline and draw solution lines on the grid.
- **Words List:** Click any word on the right panel to isolate and highlight it in amber.
- **`SAVE`:** Export the annotated result as a PNG image.

### 4. Run the standalone CLI solver (`./solver`)
```bash
./solver grid horizontal
./solver grid-fuzzy BONJOUR
```

### 5. Clean build artifacts
```bash
make clean    # Removes object files
make fclean   # Removes object files and executables
make re       # Full rebuild
```

---

## Validation & Results

- **MLP Test Accuracy:** `99.67%` on 5,148 unseen images from `LetterLab-Lite` (disjoint 80 / 10 / 10 split, 15 epochs, $\eta = 0.1$).
- **End-to-End Pipeline:** `41 / 42` words found (`97.6%`) across Level 1 & Level 2 test grids (`level_1_image_1.png`: 9/9, `level_1_image_2.png`: 13/13, noisy Level 2: 10/10, crumpled Level 2: 9/10).
- **Memory Safety:** Validated with **AddressSanitizer** (`-fsanitize=address,undefined`) and **Valgrind** (`0 bytes in 0 blocks in use at exit` on `./solver`).

---

## Authors

- **Mathis Nguyen Mory** ([@byfrxst](https://github.com/byfrxst)) — Solver (`solver.c`), fuzzy matching, pipeline integration (`pipeline.c`), SDL2 GUI (`gui.c`) & build system (`Makefile`)
- **Haytam Tourabi** — Image preprocessing, noise reduction (`CLEAN`), auto-rotation & layout segmentation
- **Noah Ozenne** ([@MiphaII](https://github.com/MiphaII))— Neural network (MLP) from scratch, training pipeline & Fisher–Yates shuffling

---

## License

This project is licensed under the Apache 2.0 License — see the [LICENSE](LICENSE) file for details.
