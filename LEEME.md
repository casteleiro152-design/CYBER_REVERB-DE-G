# CYBER REVERB - Plugin VST3 para Windows (64 bits)

Plugin de reverberacion estereo con **Gate Reverb ochentera**, filtros High Pass / Low Pass, Pre-Delay, 12 presets de fabrica y estetica Synthwave/Neon, desarrollado en C++ con JUCE y CMake.

---

## Guia paso a paso: Compilar en GitHub Actions (sin instalar nada en tu PC)

### 1. Extraer el archivo ZIP
1. Haz clic derecho sobre `CYBER_REVERB_PROYECTO.zip`.
2. Selecciona **Extraer todo...** y abre la carpeta `CYBER_REVERB`.
3. Veras carpetas como `.github`, `Source`, `Presets`, `Assets`, y archivos como `CMakeLists.txt` y `LEEME.md`.

### 2. Crear un repositorio en GitHub
1. Entra a [https://github.com](https://github.com) e inicia sesion.
2. Haz clic en el boton **`+`** (arriba a la derecha) -> **New repository**.
3. Ponle de nombre `cyber-reverb`.
4. Dejalo en **Public** o **Private** y haz clic en **Create repository** (no marques ninguna casilla extra).

### 3. Subir los archivos del proyecto
1. En la pagina de tu repositorio nuevo, haz clic en el enlace **uploading an existing file**.
2. Arrastra **todo el contenido que esta DENTRO de la carpeta `CYBER_REVERB`** (incluyendo la carpeta `.github`, `Source`, `Presets`, `Assets`, `CMakeLists.txt`, `LEEME.md`, `compilar_windows.bat` y `.gitignore`).
   - **Nota importante:** En Windows, asegurate de tener activada la opcion "Elementos ocultos" en el Explorador de archivos para ver y subir la carpeta `.github`.
3. Abajo, escribe un mensaje como `Subida inicial de Cyber Reverb` y haz clic en **Commit changes**.

### 4. Acceder a GitHub Actions
1. En la parte superior de tu repositorio, haz clic en la pestana **Actions**.

### 5. Ejecutar la compilacion
- Al subir los archivos a la rama `main`, la compilacion (**Build Cyber Reverb VST3 (Windows x64)**) comenzara automaticamente.
- Si deseas lanzarla manualmente: haz clic en **Build Cyber Reverb VST3 (Windows x64)** en el menu izquierdo -> boton **Run workflow** -> **Run workflow**.

### 6. Identificar si termino correctamente
- Espera unos 4 a 8 minutos mientras GitHub descarga JUCE y compila el plugin en Windows.
- Cuando veas un **circulo verde con palomita (check)**, significa que la compilacion y la verificacion del archivo VST3 terminaron con exito.

### 7. Descargar el Artifact
1. Haz clic sobre el nombre de la ejecucion completada (la que tiene el check verde).
2. Baja hasta la seccion **Artifacts**.
3. Haz clic en **`Cyber-Reverb-VST3-Windows-x64`** para descargar el ZIP con tu plugin ya compilado.

### 8. Extraer el archivo VST3
1. Descomprime el ZIP descargado de GitHub.
2. Dentro encontraras la carpeta **`Cyber Reverb.vst3`** (ese es el plugin VST3 completo).

### 9. Instalarlo en Windows
Copia la carpeta completa **`Cyber Reverb.vst3`** en la ruta estandar de VST3 de Windows:
```
C:\Program Files\Common Files\VST3\
```
*(Si Windows pide permisos de administrador, haz clic en Continuar).*

### 10. Hacer que REAPER lo detecte
1. Abre **REAPER** (64 bits).
2. Ve a **Options -> Preferences** (o presiona `Ctrl + P`).
3. En el menu izquierdo, entra a **Plug-ins -> VST**.
4. Verifica que `C:\Program Files\Common Files\VST3` este en la lista de rutas.
5. Haz clic en **Re-scan** -> **Re-scan VST paths for new/modified plug-ins**.
6. Abre la ventana de FX en cualquier pista y busca **Cyber Reverb**.

---

## Compilacion local (Opcional)
Si tienes instalados **Visual Studio 2022** (con carga de trabajo de C++), **CMake** y **Git** en tu PC con Windows:
1. Haz doble clic en `compilar_windows.bat`.
2. Al finalizar, encontraras el plugin en:
   `build\CyberReverb_artefacts\Release\VST3\Cyber Reverb.vst3`
