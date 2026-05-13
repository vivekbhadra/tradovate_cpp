````md
# Building `tradovate_cpp` on Windows Using WSL

This guide explains how to build and run the `tradovate_cpp` project on Windows using WSL, Windows Subsystem for Linux.

WSL is the recommended option for students because it provides an Ubuntu environment inside Windows and avoids the need for Visual Studio or Windows-specific C++ compiler setup.

---

## Step 1: Install WSL

Open PowerShell as Administrator and run:

```powershell
wsl --install
````

Restart Windows if prompted.

---

## Step 2: Open Ubuntu

After the restart, open Ubuntu from the Windows Start Menu.

---

## Step 3: Update Ubuntu

Run:

```bash
sudo apt update
sudo apt upgrade -y
```

---

## Step 4: Install Required Build Tools

Run:

```bash
sudo apt install -y git build-essential cmake curl zip unzip tar pkg-config
```

This installs Git, GCC, G++, Make, CMake, and supporting tools required to build the C++ project.

---

## Step 5: Install vcpkg

Run:

```bash
git clone https://github.com/microsoft/vcpkg ~/vcpkg
~/vcpkg/bootstrap-vcpkg.sh
```

---

## Step 6: Install C++ Libraries

Run:

```bash
~/vcpkg/vcpkg install cpr nlohmann-json
```

This installs:

```text
cpr: HTTP client library for C++
nlohmann-json: JSON library for C++
```

---

## Step 7: Open the Project Directory

Run:

```bash
cd ~/tradovate_cpp
```

---

## Step 8: Pull the Latest Code

Run:

```bash
git pull
```

---

## Step 9: Configure the Project

Run:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=~/vcpkg/scripts/buildsystems/vcpkg.cmake
```

---

## Step 10: Build the Project

Run:

```bash
cmake --build build --config Release
```

---

## Step 11: Run the Application

Run:

```bash
./build/tradovate_cpp
```

---


```
```
