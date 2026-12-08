# Instalación automática de GCC

Estado: implementado, compilado y probado con la descarga real de nuwen.net (autorizada por Markel el 2026-12-08). Sin verificar por beta testers en un PC limpio.

## Qué hace

El port de Blanco 2 / Negro 2 compila el código recompilado con GCC. Antes había que tener un `gcc.exe` (MSYS2, el del launcher de Mario Party 9 o uno elegido a mano). Ahora el launcher lo instala solo:

0. **Automático:** al pulsar **Instalar** o **Actualizar** un port, si no hay ningún compilador válido, el launcher instala GCC primero y después sigue con la instalación del port, sin más pasos. Si falla, el aviso explica el motivo y el botón vuelve a intentarlo.
1. A mano: en la página de instalación, sección «Compilador», aparece **Instalar GCC automáticamente**.
2. Un diálogo explica qué se descarga, de dónde, cuánto ocupa y dónde va, y pide confirmación («Descargar e instalar»).
3. Se ve la fase y el progreso (MB descargados, MB escritos al descomprimir) y hay un botón **Cancelar**.
4. Al terminar, el launcher usa ese GCC si no se ha elegido otro.

Sin permisos de administrador, sin tocar el PATH y sin ventanas de consola (los procesos se lanzan con `CREATE_NO_WINDOW`).

## Versión fijada

| Campo | Valor |
|---|---|
| Paquete | MinGW-w64 GCC 15.2.0, distribución nuwen.net 20.0 |
| URL | `https://nuwen.net/files/mingw/mingw-20.0.exe` |
| SHA-256 | `bce8bdaa095848561488d34fd80371a1f36eb0a590202eb534f32e026e5cd8ef` |
| Descarga | 62 MB reales (nuwen anuncia 65,5 MB; autoextraíble 7-Zip) |
| Instalado | unos 700 MB |
| Compilador | `MinGW/bin/gcc.exe` |

Es la misma versión y la misma huella que ya usa el launcher de Mario Party 9 (`mp9-recomp/launcher/src/toolchain.cpp`). El GCC de Mario Party 9 instalado en este PC responde `15.2.0` y `x86_64-w64-mingw32`, que es justo lo que exige la comprobación final.

La descarga solo se permite desde `https://nuwen.net/`. Aun así, la huella se comprueba siempre antes de ejecutar nada.

## Dónde se instala

```
%LOCALAPPDATA%\WiiLauncher\toolchains\
  .instalacion.lock          (solo mientras se instala; se borra solo)
  downloads\mingw-20.0.exe.part   (descarga a medias, para continuar)
  mingw-20.0\                 (instalación terminada)
    .wl-toolchain.json        (marca: id, huella y versión)
    MinGW\bin\gcc.exe
```

La carpeta es común a todos los ports del launcher: el que la instale primero la deja lista para los demás. Una instalación solo cuenta como buena si tiene la marca con la misma huella y versión; si se cambia la versión fijada, la vieja no se confunde con la nueva.

Orden de búsqueda del compilador al compilar el port: `WL_GEN5_CC`, `mingw\bin\gcc.exe` junto al runtime, **este GCC automático**, el de Mario Party 9, y MSYS2 (`MSYS2_ROOT` o `C:\msys64`).

## Fases y recuperación

| Fase | Qué pasa | Si falla o se cancela |
|---|---|---|
| Espacio | Antes de descargar se comprueba que haya 800 MB libres más 80 MB si falta el archivo. | Error claro con los MB que faltan; no se descarga nada. |
| Descarga | A `downloads\<archivo>.part`, con cabecera `Range` si ya había una parte. Acepta 200 (empieza de cero) y 206 (continúa). Hasta 3 intentos con pausa de 2 s, cada uno continuando la parte. | Cancelar conserva la parte. El siguiente intento continúa desde ese byte. |
| Huella | Tamaño (si se fija) y SHA-256 del archivo entero. Si coinciden, se renombra a su nombre final. | Si no coincide, se borra la parte y se pide reintentar. |
| Extracción | `<archivo> -y -o<carpeta temporal>` en `mingw-20.0.instalando-<pid>`. | La carpeta temporal se borra. El archivo verificado se conserva, así que el reintento no descarga otra vez. |
| Comprobación | `gcc -dumpfullversion` debe dar `15.2.0`, y `gcc -dumpmachine` debe contener `x86_64` y `mingw32`. | Se borra la carpeta temporal. |
| Final | Renombra la carpeta temporal a `mingw-20.0`, escribe la marca y borra el archivo descargado. | — |

Si el launcher se cierra a mitad, en el siguiente intento se borran las carpetas temporales y cualquier carpeta final sin marca. Un candado de archivo impide que dos ventanas del launcher instalen a la vez.

## Pruebas

`wl_pokemon_toolchain_tests`, en CTest, prueba el instalador en un entorno limpio: una carpeta temporal propia en `%TEMP%\wl-toolchain-tests`, una descarga simulada desde un archivo local (respetando el desplazamiento de continuación) y un autoextraíble sintético (`tests/fake_toolchain.cpp`) que hace también de `gcc`. No necesita red ni compilador real.

| Caso | Resultado |
|---|---|
| Instalación desde cero: fases en orden, marca escrita y archivo borrado; la segunda llamada no descarga | PASS |
| Huella incorrecta: error que menciona SHA-256, sin `.part` y sin instalación | PASS |
| Cancelación a mitad de descarga: se conserva la parte; el reintento pide el byte exacto donde se quedó y termina bien | PASS |
| Restos de una instalación interrumpida (carpeta temporal y carpeta final sin marca): se limpian y se reinstala | PASS |
| Extracción que falla: error, sin instalación; el reintento no vuelve a descargar | PASS |
| Cancelación durante la extracción: se mata el proceso y no quedan carpetas | PASS |
| La carpeta común es `%LOCALAPPDATA%\WiiLauncher\toolchains` y la versión real apunta a nuwen.net con huella de 64 caracteres | PASS |

CTest completo: 6/6.

### Descarga real (2026-12-08)

Con la herramienta `wl_pokemon_toolchain [carpeta] [--cancelar-a MB]` (mismo código que el launcher) en una carpeta de prueba de `%TEMP%`: se canceló a los 20 MB (la parte quedó en 20 971 520 bytes), el segundo intento continuó desde 20,1 MB, y pasaron la huella, la extracción y la comprobación (`15.2.0`, `x86_64-w64-mingw32`). La marca era correcta. Después se borró la copia de prueba para no duplicar 700 MB: en este PC se reutiliza el GCC de Mario Party 9.

## Limitaciones

- **Sin probar por testers.** Falta que un tester sin compilador pulse Instalar en un PC limpio.
- **Espacio en disco.** La instalación ocupa unos 700 MB; se comprueba antes de descargar.
- **El servidor no continúa una descarga.** Si responde 200 en vez de 206, la descarga empieza de cero, y la huella decide.
- **Solo Windows.** En otros sistemas la función devuelve un error claro; el launcher solo se distribuye para Windows.
- **Entorno limpio real.** No se ha probado en un Windows recién instalado ni en una máquina virtual. Las pruebas usan carpetas aisladas y no dependen de nada instalado en el PC aparte del propio test.
