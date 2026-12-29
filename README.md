# runik

## Lo que lee la GUI al iniciar

Tres archivos de la raíz de la rama `main` de este repositorio. Cambiarlos no necesita otra APK ni otra versión:

| Archivo | Qué tiene |
|---|---|
| [`apps.json`](apps.json) | Las aplicaciones |
| [`ejemplos.json`](ejemplos.json) | Los ejemplos y los demos de plugins |
| [`instrucciones.json`](instrucciones.json) | Lo que hay para cada usuario |

`apps.json` y `ejemplos.json` tienen el mismo formato:

```json
[
    { "id": "ss", "nombre": "Sistema Solar", "url": "https://github.com/nextsigner/sistema-solar" }
]
```

- `id`: el código que se puede escribir en la pantalla principal en lugar de la url. Sin espacios y sin repetir.
- `descripcion` (opcional): se ve debajo del nombre.
- `grupo` (opcional, en `ejemplos.json`): el título bajo el que aparece, por ejemplo `Demos de plugins`. Sin grupo va en `Ejemplos`.

Las dos listas se ven con el botón **Apps disponibles** y, en el modo para no videntes, en **Aplicaciones**.
Una app que está en las dos aparece una sola vez. Si alguno no se puede leer (por ejemplo, sin internet), se usa el que
viene dentro de la APK (qrc).

## Usuarios e instrucciones a distancia (instrucciones.json)

Cada celular tiene un número de usuario de 8 dígitos. Al iniciar, Runik y Juegos leen `instrucciones.json` de este
repositorio y aplican lo que haya para ese usuario. Ver [INSTRUCCIONES.md](INSTRUCCIONES.md).
