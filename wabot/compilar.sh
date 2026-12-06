#!/bin/sh
# Compila wabot para Android (arm64) y lo deja donde lo toma el APK:
#   android/libs/arm64-v8a/libwabot.so
# Necesita Go 1.26 o más nuevo (https://go.dev/dl/) e internet para bajar las librerías
# la primera vez. No necesita el NDK: es Go puro (sin cgo).
# Uso, desde la carpeta wabot:  sh compilar.sh
set -e
cd "$(dirname "$0")"
go mod tidy
CGO_ENABLED=0 GOOS=android GOARCH=arm64 go build -trimpath -ldflags="-s -w" \
    -o ../android/libs/arm64-v8a/libwabot.so .
ls -la ../android/libs/arm64-v8a/libwabot.so
