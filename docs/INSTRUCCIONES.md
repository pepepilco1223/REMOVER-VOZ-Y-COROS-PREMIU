# REMOVER VOZ Y COROS PREMIUN - J.L

## A. Obtener el plugin compilado (una sola vez)
El código está completo, pero el `.vst3` de Windows debe compilarse en Windows. GitHub lo hace gratis:

1. Crea una cuenta en https://github.com y un repositorio nuevo (puede ser privado).
2. Descomprime el ZIP del proyecto. En el repositorio pulsa **uploading an existing file** y arrastra
   **todo el contenido** de la carpeta (incluida `.github`). Pulsa **Commit changes**.
3. Abre la pestaña **Actions** -> **Compilar VST3 para Windows** (si no empezó sola, **Run workflow**).
4. Espera a que aparezca el visto verde.
5. Entra en esa ejecución y descarga **REMOVER-VOZ-Y-COROS-JL-Windows** (abajo, en *Artifacts*).

Si sale una X roja, abre el paso fallido, copia el texto del error y envíalo para corregirlo.

Si no ves la carpeta `.github` en la pestaña Actions, créala en GitHub con **Add file > Create new file**,
nombre `.github/workflows/build.yml`, y pega el contenido de ese archivo.

## B. Instalar en Windows (10 u 11, 64 bits)
1. Descomprime la descarga.
2. Clic derecho en `instalar.bat` -> **Ejecutar como administrador**.
   Manual: copia la carpeta `.vst3` completa en `C:\Program Files\Common Files\VST3\`.

Los modelos de IA y `onnxruntime.dll` ya van dentro del `.vst3`. No hace falta internet para usarlo.
Si Windows pide el "Microsoft Visual C++ Redistributable", instala la versión x64 desde la web de Microsoft.

## C. Usar en Adobe Audition
1. **Efectos > Administrador de plugins de audio > Buscar plug-ins**. Comprueba que esté activado.
2. Abre una canción en el editor de forma de onda (o una pista) y añade el efecto al **Rack de efectos**
   desde **VST3**.
3. En el plugin pulsa **Abrir audio** (o arrastra el archivo) y elige la canción **desde el disco**.
4. Elige un preset, ajusta las perillas y pulsa **Procesar**.
5. El WAV resultante se guarda junto al original. Arrástralo a Audition para editarlo.

**Escuchar antes de guardar:** activa **Escuchar** y pulsa reproducir en Audition. Suena el resultado desde
el principio de la canción. Mueve las perillas en vivo y pulsa **Guardar** para exportar esa mezcla.
Desactiva **Escuchar** al terminar. No uses "Aplicar" del rack: el plugin no reemplaza el audio abierto.

## Controles
| Control | Qué hace |
|---|---|
| Voces / Coros | Cuánto se elimina (en Solo Voces / Solo Coros: cuánto se extrae). Instantáneo. |
| Intensidad | 50% = resultado del modelo. Más: quita más restos de voz. Menos: protege instrumentos. Requiere Procesar. |
| Calidad | Rápida / Alta / Estudio. Estudio tarda bastante más. Requiere Procesar. |
| Configuración | Carpetas, WAV 24 o 32 bits, guardar las 3 pistas (instrumental, voz, coros). |

## Presets
| Preset | Voces | Coros | Intensidad | Calidad |
|---|---|---|---|---|
| Voces y Coros | 100 | 100 | 50 | Alta |
| Solo Música | 100 | 100 | 65 | Alta |
| Solo Voces | extrae 100 | - | 50 | Alta |
| Solo Coros | - | extrae 100 | 50 | Alta |
| Karaoke (conserva coros) | 100 | 0 | 40 | Alta |
| Eliminar Voz Principal | 100 | 0 | 50 | Alta |
| Eliminar Coros | 0 | 100 | 50 | Alta |
| Separación Profesional (+3 pistas) | 100 | 100 | 50 | Estudio |
| Máxima Eliminación | 100 | 100 | 100 | Estudio |
| Calidad de Estudio | 100 | 100 | 35 | Estudio |

## Límites reales
- Ninguna IA separa de forma perfecta: pueden quedar restos, sobre todo con reverberación.
- Separar **voz principal de coros** es menos preciso que separar voz de música.
- Procesa con la CPU. Canciones de hasta 20 minutos.
- El proceso se hace a 44.1 kHz; el resultado conserva la frecuencia del original. La música se obtiene
  restando las voces del original, así que el resto del audio queda intacto.

## Créditos y licencias
Modelos Kim Vocal 2 y UVR-MDX-NET Karaoke 2 (proyecto Ultimate Vocal Remover: citar a sus autores).
ONNX Runtime (MIT), pocketfft (BSD), JUCE 8 (AGPLv3 o licencia comercial). Antes de **vender o distribuir**
el plugin, revisa la licencia de JUCE y las condiciones de los modelos.
