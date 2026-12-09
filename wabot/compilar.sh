#!/bin/sh
# Compila wabot para Android en 64 y 32 bits y lo deja donde lo toma el APK:
#   android/libs/arm64-v8a/libwabot.so     (64 bits, Go puro, sin NDK)
#   android/libs/armeabi-v7a/libwabot.so   (32 bits, necesita el NDK)
# Necesita Go 1.26 o más nuevo (https://go.dev/dl/) e internet para bajar las librerías
# la primera vez.
# Go no deja compilar Android de 32 bits sin el NDK (solo arm64 se puede sin cgo), por eso
# el de 32 bits usa el clang del NDK. Toma el NDK más nuevo de ~/Android/Sdk/ndk/; para usar
# otro: NDK=/ruta/al/ndk sh compilar.sh
#
# Uso, desde la carpeta wabot:
#   sh compilar.sh          -> los dos
#   sh compilar.sh 64       -> solo arm64-v8a
#   sh compilar.sh 32       -> solo armeabi-v7a
set -e
cd "$(dirname "$0")"
QUE="${1:-todos}"

go mod tidy

if [ "$QUE" = "todos" ] || [ "$QUE" = "64" ]; then
    echo "== wabot arm64-v8a (64 bits) =="
    mkdir -p ../android/libs/arm64-v8a
    CGO_ENABLED=0 GOOS=android GOARCH=arm64 go build -trimpath -ldflags="-s -w" \
        -o ../android/libs/arm64-v8a/libwabot.so .
    ls -la ../android/libs/arm64-v8a/libwabot.so
fi

if [ "$QUE" = "todos" ] || [ "$QUE" = "32" ]; then
    echo "== wabot armeabi-v7a (32 bits) =="
    if [ -z "$NDK" ]; then
        NDK=$(ls -d "$HOME"/Android/Sdk/ndk/* 2>/dev/null | sort -V | tail -n 1)
    fi
    CC32="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/armv7a-linux-androideabi24-clang"
    if [ ! -x "$CC32" ]; then
        echo "compilar.sh: no encontré el clang del NDK en: $CC32"
        echo "compilar.sh: indicá el NDK así: NDK=/ruta/al/ndk sh compilar.sh 32"
        exit 1
    fi
    echo "NDK: $NDK"
    mkdir -p ../android/libs/armeabi-v7a
    CGO_ENABLED=1 GOOS=android GOARCH=arm GOARM=7 CC="$CC32" \
        go build -trimpath -ldflags="-s -w" \
        -o ../android/libs/armeabi-v7a/libwabot.so .
    ls -la ../android/libs/armeabi-v7a/libwabot.so
fi
