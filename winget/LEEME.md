# Publicar NovaDAW en winget (gratis)

`winget` es el gestor de paquetes oficial de Windows. Publicar en él es **gratuito**
y no necesita certificado de pago. Una vez aceptado, cualquiera instala NovaDAW con:

```
winget install 43aye3.NovaDAW
```

El manifiesto está en `manifests/4/43aye3/NovaDAW/6.6/` y apunta al instalador
que ya está publicado en este repo (`descargas/NovaDAW-Instalador-v6.6.zip`),
con su SHA256 ya calculado.

## Paso 1 — Validar y probar en tu PC con Windows

```
winget validate --manifest manifests\4\43aye3\NovaDAW\6.6
winget install --manifest manifests\4\43aye3\NovaDAW\6.6
```

El segundo comando instala NovaDAW desde el manifiesto local para comprobar que
el instalador silencioso (`/S`) funciona antes de enviarlo.

## Paso 2 — Enviar al repositorio oficial

**Opción A (recomendada): wingetcreate**

```
winget install Microsoft.WingetCreate
wingetcreate submit --token <TU_TOKEN_DE_GITHUB> manifests\4\43aye3\NovaDAW\6.6
```

El token es un *Personal Access Token* de GitHub (clásico, permiso `public_repo`),
gratuito, que creas en github.com → Settings → Developer settings → Tokens.

**Opción B: Pull Request manual**

1. Haz un *fork* de `https://github.com/microsoft/winget-pkgs`.
2. Copia la carpeta `manifests/4/43aye3/NovaDAW/6.6/` a la misma ruta del fork.
3. Abre un Pull Request. Un bot valida el manifiesto automáticamente.

## Notas

- **SmartScreen**: como el instalador está firmado con certificado autofirmado,
  la primera vez Windows puede mostrar un aviso de SmartScreen. Desaparece solo
  cuando el instalador acumula descargas/reputación, o antes si algún día usas
  un certificado comercial. No afecta a la aceptación en winget.
- **Actualizar a una versión futura**: sube el nuevo instalador a `descargas/`,
  crea una carpeta `manifests/4/43aye3/NovaDAW/<nueva-version>/` con la URL y el
  nuevo SHA256, y repite el Paso 2. `wingetcreate update 43aye3.NovaDAW` lo
  automatiza.
