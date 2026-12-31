# Compilar

Fonte oficial: COMPILING.md, na raiz. Exige compilador com C++20.

## Linux
Bibliotecas: veja a lista em .github/workflows/ci-linux.yml
(inclui libsdl3-dev, que pode faltar em distribuições antigas).

    mkdir build && cd build
    cmake .. -DCMAKE_BUILD_TYPE=RelWithDebInfo
    cmake --build . -j $(nproc)
    ctest

Em Docker, sem interface gráfica: acrescente -DOPTION_DEDICATED=ON.

## Windows
Visual Studio 2022 ou mais novo, mais vcpkg:

    .\vcpkg install --triplet=x64-windows-static

    mkdir build
    cd build
    cmake .. -G"Visual Studio 17 2022" -DCMAKE_TOOLCHAIN_FILE="<vcpkg>\scripts\buildsystems\vcpkg.cmake" -DVCPKG_TARGET_TRIPLET="x64-windows-static"
    cmake --build . --config RelWithDebInfo

## Gráficos
Instale o OpenGFX (e, se quiser, OpenSFX e OpenMSX) pelo site do OpenTTD.
