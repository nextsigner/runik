# runik

## Lista de apps (apps.json)

Al iniciar, Runik lee `apps.json` de la raíz de la rama `main` de este repositorio
(`https://raw.githubusercontent.com/nextsigner/runik/main/apps.json`).
Cada app tiene su código (`id`), su nombre y la url del repositorio:

```json
[
    { "id": "ss", "nombre": "Sistema Solar", "url": "https://github.com/nextsigner/sistema-solar" }
]
```

Dos datos más son opcionales: `descripcion`, que se ve debajo del nombre, y `grupo`, que la muestra al final de la lista,
bajo ese título (por ejemplo `"grupo": "Demos de plugins"`). La lista se ve con el botón **Apps disponibles** y, en el
modo para no videntes, en **Aplicaciones**.

En la pantalla principal se puede escribir el código (por ejemplo `ss`) en lugar de la url.
Si no se puede leer (por ejemplo, sin internet), Runik usa el `apps.json` que viene dentro de la APK (`qrc:/apps.json`).

## Usuarios e instrucciones a distancia (instrucciones.json)

Cada celular tiene un número de usuario de 8 dígitos. Al iniciar, Runik y Juegos leen `instrucciones.json` de este
repositorio y aplican lo que haya para ese usuario. Ver [INSTRUCCIONES.md](INSTRUCCIONES.md).
