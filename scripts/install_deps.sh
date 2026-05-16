#!/usr/bin/env bash
set -euo pipefail

WITH_CUDA=0

for arg in "$@"; do
  case "$arg" in
    --with-cuda)
      WITH_CUDA=1
      ;;
    --help|-h)
      cat <<'USAGE'
Usage: ./scripts/install_deps.sh [--with-cuda]

Installs development dependencies for the Conway Game of Life project:
  - C++ compiler and build tools
  - CMake
  - OpenMP runtime/development package where needed
  - MPI development packages
  - SFML development packages

CUDA is optional because GPU drivers/toolkits are system-specific:
  ./scripts/install_deps.sh --with-cuda
USAGE
      exit 0
      ;;
    *)
      echo "Unknown argument: $arg" >&2
      exit 1
      ;;
  esac
done

require_sudo() {
  if [[ "${EUID}" -eq 0 ]]; then
    SUDO=""
  else
    SUDO="sudo"
  fi
}

install_apt() {
  require_sudo
  $SUDO dpkg --configure -a
  $SUDO apt-get -o Acquire::ForceIPv4=true update
  $SUDO apt-get -o Acquire::ForceIPv4=true install -y \
    build-essential \
    cmake \
    ninja-build \
    pkg-config \
    libomp-dev \
    openmpi-bin \
    libopenmpi-dev \
    libsfml-dev

  if [[ "$WITH_CUDA" -eq 1 ]]; then
    $SUDO apt-get -o Acquire::ForceIPv4=true install -y nvidia-cuda-toolkit || {
      echo "CUDA toolkit installation failed from apt. Install CUDA from NVIDIA packages if your distro does not provide nvidia-cuda-toolkit." >&2
      exit 1
    }
  fi
}

install_dnf() {
  require_sudo
  $SUDO dnf install -y \
    gcc-c++ \
    cmake \
    ninja-build \
    pkgconf-pkg-config \
    libgomp \
    openmpi \
    openmpi-devel \
    SFML-devel

  if [[ "$WITH_CUDA" -eq 1 ]]; then
    $SUDO dnf install -y cuda-toolkit || {
      echo "CUDA toolkit installation failed from dnf. Configure NVIDIA CUDA repositories for your Fedora/RHEL version and rerun." >&2
      exit 1
    }
  fi
}

install_pacman() {
  require_sudo
  $SUDO pacman -Sy --needed \
    base-devel \
    cmake \
    ninja \
    openmp \
    openmpi \
    sfml

  if [[ "$WITH_CUDA" -eq 1 ]]; then
    $SUDO pacman -Sy --needed cuda
  fi
}

install_zypper() {
  require_sudo
  $SUDO zypper refresh
  $SUDO zypper install -y \
    gcc-c++ \
    cmake \
    ninja \
    libgomp1 \
    openmpi \
    openmpi-devel \
    libsfml-devel

  if [[ "$WITH_CUDA" -eq 1 ]]; then
    $SUDO zypper install -y cuda-toolkit || {
      echo "CUDA toolkit installation failed from zypper. Configure NVIDIA CUDA repositories for your openSUSE version and rerun." >&2
      exit 1
    }
  fi
}

if command -v apt-get >/dev/null 2>&1; then
  install_apt
elif command -v dnf >/dev/null 2>&1; then
  install_dnf
elif command -v pacman >/dev/null 2>&1; then
  install_pacman
elif command -v zypper >/dev/null 2>&1; then
  install_zypper
else
  echo "Unsupported package manager. Install manually: C++ compiler, CMake, OpenMP, OpenMPI, SFML, optionally CUDA." >&2
  exit 1
fi

echo
echo "Dependencies installed."
echo "Suggested build:"
echo "  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DENABLE_OPENMP=ON -DENABLE_MPI=ON -DENABLE_SFML=ON"
echo "  cmake --build build -j"
if [[ "$WITH_CUDA" -eq 1 ]]; then
  echo
  echo "CUDA requested. Verify with:"
  echo "  nvcc --version"
  echo "Then build with:"
  echo "  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DENABLE_CUDA=ON"
fi
