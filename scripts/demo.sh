#!/usr/bin/env bash
# This file is a copy-paste demo checklist. Each command is on its own line.

# Build (Release, optional backends)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DENABLE_OPENMP=ON -DENABLE_MPI=ON -DENABLE_SFML=ON -DENABLE_CUDA=ON
cmake --build build -j

# Correctness test (seq vs OpenMP, plus MPI/CUDA when built)
ctest --test-dir build --output-on-failure

# Extra correctness checks by comparing final boards
./build/pattern_maker --width 50 --height 30 --pattern pulsar --output patterns/correctness_demo.txt
./build/game_of_life --engine seq --input patterns/correctness_demo.txt --steps 50 --headless --output results/seq_correctness.txt
./build/game_of_life --engine openmp --input patterns/correctness_demo.txt --steps 50 --headless --output results/openmp_correctness.txt
diff -q results/seq_correctness.txt results/openmp_correctness.txt
mpirun -np 2 ./build/game_of_life --engine mpi --input patterns/correctness_demo.txt --steps 50 --headless --output results/mpi_correctness.txt
diff -q results/seq_correctness.txt results/mpi_correctness.txt
./build/game_of_life --engine cuda --input patterns/correctness_demo.txt --steps 50 --headless --output results/cuda_correctness.txt
diff -q results/seq_correctness.txt results/cuda_correctness.txt

# Demo: sequential, built-in pattern (glider)
./build/game_of_life --engine seq --width 80 --height 60 --steps 80 --pattern glider --headless --benchmark

# Demo: OpenMP GUI (use on WSL)
./build/game_of_life --engine openmp --width 200 --height 160 --steps 300 --random 0.25 --gui --delay-ms 16

# Demo: OpenMP speedup on random board + CSV output
./build/game_of_life --engine openmp --width 800 --height 600 --steps 200 --threads 8 --random 0.25 --headless --benchmark --csv results/openmp_demo.csv

# Demo: MPI parallel run (headless)
mpirun -np 4 ./build/game_of_life --engine mpi --width 200 --height 160 --steps 300 --random 0.25 --headless --benchmark

# Demo: CUDA benchmark + CSV output
./build/game_of_life --engine cuda --width 1200 --height 800 --steps 200 --random 0.25 --headless --benchmark --csv results/cuda_demo.csv

# Demo: generate pattern file and run it
./build/pattern_maker --width 40 --height 20 --pattern pulsar --output patterns/pulsar_demo.txt
./build/game_of_life --engine seq --input patterns/pulsar_demo.txt --steps 60 --headless --benchmark

# Demo: custom cells pattern
./build/pattern_maker --width 30 --height 20 --cells "1,1 2,2 3,2 1,3 2,3" --output patterns/custom_demo.txt
./build/game_of_life --engine openmp --input patterns/custom_demo.txt --steps 100 --headless --benchmark

# Demo: save frames every N steps (PGM)
./build/game_of_life --engine seq --width 120 --height 90 --steps 60 --random 0.2 --save-every 10 --output frames

# Demo: visual mode (pause/step/reset/save) if SFML built
./build/game_of_life --engine openmp --width 120 --height 90 --steps 400 --pattern pulsar --visual --delay-ms 30

# Pattern tools (interactive + painter)
./build/pattern_maker --width 30 --height 15 --interactive --output patterns/manual.txt
./build/pattern_painter --width 80 --height 50 --cell-size 12 --output patterns/painted.txt
