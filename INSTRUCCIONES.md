# Usuarios e instrucciones a distancia

La primera vez que se usa Runik (o Juegos) en un celular se genera un **ID de usuario** de 8 dígitos y se guarda ahí.
Se ve en el menú, en *Acerca de*. Se pierde al desinstalar Runik o borrar sus datos: después es un usuario nuevo.

En cada inicio, `Main.qml` de Runik y `main.qml` de Juegos leen
[instrucciones.json](instrucciones.json) de la rama `main` de este repositorio:

| Situación | Qué pasa |
|---|---|
| El ID está | Se aplican sus instrucciones |
| El ID no está | Llega un aviso por Pushover, una sola vez, y se le pide un nombre. Al guardarlo llega otro aviso con el ID y el nombre |
| Elige *Ahora no* | Se le vuelve a preguntar en el próximo inicio |
| Sin internet, o el JSON está mal escrito | No avisa ni pregunta. Usa las últimas instrucciones que recibió |

Si Runik se abre con un ícono o un enlace se hace la misma revisión, pero sin pedir el nombre, para no demorar la app.

## El archivo

```json
{
    "35135112": {
        "nombre": "Paula",
        "runik": { "autoLoad": true },
        "juegos": { "noVidente": true }
    },
    "00001111": {
        "nombre": "Prueba",
        "runik": {
            "qml": [
                "import QtQuick",
                "Timer {",
                "    running: true",
                "    interval: 2000",
                "    onTriggered: app.l('Hola desde las instrucciones')",
                "}"
            ]
        }
    }
}
```

El ID va entre comillas. Para solo registrar a alguien alcanza con `"35135112": { "nombre": "Paula" }`.

**`runik`**

| Clave | Valor | Qué hace |
|---|---|---|
| `autoLoad` | `true` | Se saltea siempre la pantalla de Runik: actualiza y abre la última aplicación usada. También en el modo para no videntes, sin la espera de 9 segundos. Si todavía no usó ninguna, queda en Runik |
| `autoLoad` | `false` | Queda siempre en la pantalla de Runik |
| `uIdApp` | dirección de GitHub | Cambia cuál es la última aplicación. Con `autoLoad` en `true`, abre siempre esa |
| `noVidente` | `true` / `false` | Modo para no videntes |
| `escalaTexto` | de `0.5` a `3` | Tamaño del texto |
| `qml` | texto o lista de renglones | Código QML que corre dentro de `Main.qml`: puede usar `app`, `apps`, `unikObj`, etc. |

**`juegos`**

| Clave | Valor | Qué hace |
|---|---|---|
| `noVidente` | `true` / `false` | En qué modo arranca Juegos |
| `qml` | texto o lista de renglones | Código QML que corre dentro de `main.qml` de Juegos: puede usar `w` |

Si el código no tiene `import`, se agrega `import QtQuick`. Corre en **cada** inicio. Si tiene un error, no corre y queda en el registro.

Lo que se cambia queda guardado en el celular: sacar `"noVidente": true` no lo apaga, hay que poner `false`.
GitHub puede tardar unos 5 minutos en entregar el archivo nuevo.

## Cuidado

- El archivo es **público**: cualquiera puede ver los ID y los nombres. Conviene usar apodos y no poner otros datos.
- El código QML corre en el celular de esa persona. Quien pueda escribir en este repositorio puede hacerlo correr.

## Partes

`UsuarioRunik.qml` (ID, lectura y avisos) es el mismo archivo en Runik, runik-start y `juegos/comun`. Se edita acá y se
copia con `copiar_a_runik_start.sh`. La prueba es `node pruebas/usuario.js`.
