# WSL Setup and Build Instructions

1. Open PowerShell as Administrator and install WSL:

```powershell
wsl --install
```

Reboot the machine if prompted.

2. Open Ubuntu from the Start Menu and install the required dependencies:

```bash
git clone https://github.com/microsoft/vcpkg ~/vcpkg
~/vcpkg/bootstrap-vcpkg.sh
~/vcpkg/vcpkg install cpr nlohmann-json
```

3. Navigate to the project directory and pull the latest code:

```bash
cd ~/tradovate_cpp
git pull
```

4. Configure, build, and run the project:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=~/vcpkg/scripts/buildsystems/vcpkg.cmake

cmake --build build --config Release

./build/tradovate_cpp
```
