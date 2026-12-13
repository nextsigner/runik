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

En la pantalla principal se puede escribir el código (por ejemplo `ss`) en lugar de la url.
Si `apps.json` no se puede leer, Runik usa el `apps.txt` anterior de nextsigner.github.io.
