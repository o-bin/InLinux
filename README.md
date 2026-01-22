# InLinux

A video editor 100% open source for Linux. Designed to be lightweight, efficient, and powerful.

## Requirements

To build this project you need:
* CMake (version 3.16 or higher)
* C++ Compiler compatible with C++17 (G++ or Clang)
* Qt 6 (Components: Core, Gui, Widgets, Multimedia, MultimediaWidgets)

## you can also install InLinux using the following method:

```
sudo add-apt-repository ppa:ivziox/ppa

sudo apt update

sudo apt install inlinux

InLinux
```

### if you want to compile from source follow the instructions below:

### Install dependencies (Ubuntu/Debian)

```bash
sudo apt install build-essential cmake qt6-base-dev qt6-multimedia-dev libqt6multimediawidgets6
```

## Build Instructions

1. Clone the repository:
```bash
git clone https://github.com/lxz-bin/InLinux.git
cd InLinux
```

2. Create a build directory:
```bash
mkdir build
cd build
```

3. Generate build files:
```bash
cmake ..
```

4. Compile:
```bash
make -j$(nproc)
```

5. Run:
```bash
./InLinux
```

## Contributing
This project uses the GPLv3 license. Contributions are welcome via Issues or Pull Requests.
