# Rownolegla Gra w zycie Conwaya

Projekt w C++17 z oddzielona logika symulacji, backendami obliczeniowymi i opcjonalna wizualizacja. Plansza uzywa `std::vector<uint8_t>`, gdzie `0` oznacza martwa komorke, a `1` zywa.

## Backendy

- `seq` - wersja referencyjna, jednowatkowa.
- `openmp` - rownolegla aktualizacja komorek przez `#pragma omp parallel for collapse(2)` i dwa bufory.
- `mpi` - poziomy podzial planszy, lokalne fragmenty z halo rows i wymiana krawedzi przez `MPI_Sendrecv`.
- `cuda` - kernel GPU na `uint8_t` z kaflem w pamieci wspoldzielonej oraz dwoma buforami na GPU. Kod ma wyrazna granice pod przyszly bit-packed storage.

Jesli OpenMP, MPI, CUDA albo SFML nie sa dostepne, projekt nadal kompiluje pozostale czesci.

## Budowanie

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Opcjonalne flagi:

```bash
cmake -S . -B build \
  -DENABLE_OPENMP=ON \
  -DENABLE_MPI=ON \
  -DENABLE_CUDA=ON \
  -DENABLE_SFML=ON
```

Test poprawnosci (seq vs OpenMP, opcjonalnie MPI/CUDA jesli zbudowane):

```bash
ctest --test-dir build --output-on-failure
```

## Tworzenie wlasnych wzorcow

Projekt buduje dodatkowe narzedzie `pattern_maker`, ktore zapisuje plansze w formacie akceptowanym przez `--input`.

Wzorzec z listy wbudowanej:

```bash
./build/pattern_maker --width 80 --height 40 --pattern pulsar --offset-x 10 --offset-y 10 --output patterns/pulsar.txt
./build/game_of_life --engine openmp --input patterns/pulsar.txt --steps 200 --headless --benchmark
```

Wlasne komorki z argumentow:

```bash
./build/pattern_maker --width 30 --height 20 --cells "1,1 2,2 3,2 1,3 2,3" --output patterns/custom.txt
./build/game_of_life --engine seq --input patterns/custom.txt --steps 100 --headless --benchmark
```

Prosty tryb interaktywny:

```bash
./build/pattern_maker --width 30 --height 15 --interactive --output patterns/manual.txt
```

Komendy w trybie interaktywnym:

- `set x y`
- `clear x y`
- `toggle x y`
- `print`
- `done`

Jesli projekt jest zbudowany z SFML, dostepne jest tez okienkowe narzedzie do malowania:

```bash
./build/pattern_painter --width 80 --height 50 --cell-size 12 --output patterns/painted.txt
./build/game_of_life --engine openmp --input patterns/painted.txt --steps 200 --headless --benchmark
```

Mozna tez edytowac istniejacy wzorzec:

```bash
./build/pattern_painter --input patterns/painted.txt --output patterns/painted_v2.txt
```

Sterowanie w `pattern_painter`:

- lewy przycisk myszy: maluj zywe komorki
- prawy przycisk myszy: usuwaj komorki
- srodkowy przycisk myszy: przelacz stan komorki
- `S`: zapisz
- `C`: wyczysc plansze
- `G`: pokaz/ukryj siatke
- `Esc`: zamknij

## Przyklady

```bash
./build/game_of_life --engine openmp --width 1000 --height 1000 --steps 500 --random 0.25 --threads 8 --headless --csv results/openmp.csv --benchmark
```

```bash
./build/game_of_life --engine seq --width 40 --height 20 --steps 200 --pattern glider --visual --delay-ms 100
```

```bash
mpirun -np 4 ./build/game_of_life --engine mpi --width 2000 --height 2000 --steps 1000 --random 0.25 --gui --delay-ms 16
```

```bash
./build/game_of_life --engine cuda --width 2000 --height 2000 --steps 1000 --random 0.25 --headless --csv results/cuda.csv --benchmark
```

```bash
mpirun -np 4 ./build/game_of_life --engine mpi --width 2000 --height 2000 --steps 1000 --random 0.25 --headless --csv results/mpi.csv --benchmark
```

## Argumenty CLI

- `--engine seq|openmp|mpi|cuda`
- `--width N`, `--height N`, `--steps N`
- `--threads N`
- `--random P`, np. `0.25`
- `--seed N`
- `--pattern glider|blinker|toad|beacon|pulsar`
- `--input path`
- `--output path`
- `--save-every N`
- `--render-every N`
- `--delay-ms N`
- `--headless` albo `--visual` (alias: `--gui`)
- `--csv path`
- `--benchmark`
- `--cuda-block N`

Jesli nie podasz `--input`, `--pattern` ani `--random`, program startuje od losowej planszy (`--random 0.25`).
Wymuszenie pustej planszy: `--random 0`.

## Wejscie i wyjscie

Format tekstowy planszy:

```text
width height
01010
00100
11100
```

`--output file.txt` zapisuje koncowa plansze jako tekst, a `--save-every N --output frames` zapisuje klatki `frame_000001.pgm` itd.

CSV benchmarku ma kolumny:

```text
engine,width,height,steps,threads,processes,block_size,total_time_ms,avg_step_ms,cells_per_second
```

Pomiar czasu obejmuje tylko wywolania `SimulationEngine::step()`. Renderowanie i zapis klatek sa poza raportowanym czasem obliczen.

## Sterowanie w trybie visual

- Spacja: pauza/wznowienie
- `N`: jedna generacja podczas pauzy
- `R`: losowy reset planszy
- `S`: zapis planszy
- `Esc`: zamkniecie okna

## Struktura

```text
src/core       Board, Config, Rules
src/engines    Sequential, OpenMP, MPI, CUDA
src/visual     Renderer, NullRenderer, SFMLRenderer
src/io         loader, writer, CSV
src/benchmark  Timer
tests          test zgodnosci seq vs OpenMP, MPI, CUDA (gdy dostepne)
```
