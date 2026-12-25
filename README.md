# DOCTOR MIX — Smart Mix Analyzer

**JL PRODUCIENDO** · *ANALIZA · MEJORA · PRODUCE MEJOR*

**DOCTOR MIX** es un plugin VST3 (y Standalone) profesional de análisis pasivo de mezclas musicales desarrollado en **C++17**, **JUCE 8** y **CMake**, diseñado específicamente para **FL Studio en Windows 10 y Windows 11**.

Recibe la señal estéreo del DAW en tiempo real **sin modificar el audio original**, realiza mediciones físicas precisas con un motor DSP seguro para tiempo real y genera recomendaciones claras y accionables adaptadas a 8 modos musicales.

---

## Características Principales

### Interfaz Profesional (Fiel a la Identidad JL PRODUCIENDO)
- Estética **negro obsidiana, bordes metálicos plateados, detalles dorados e indicadores LED verdes/amarillos/naranjas**.
- Encabezado con logotipo vectorial **JL PRODUCIENDO**, título **DOCTOR** (plateado metálico) **MIX** (dorado metálico), subtítulo **ANALIZADOR DE MEZCLA INTELIGENTE** y frase *Tu Mezcla, Nuestro Análisis*.
- Panel lateral izquierdo con:
  - Botón circular dorado animado **ANALIZAR MEZCLA** (con anillo de progreso y modo detener).
  - Barra de progreso y estado real (`Listo para analizar`, `Analizando X / Y s`, `Análisis completado`, `Análisis insuficiente`).
  - Selector de **Modo de Análisis** (8 estilos musicales).
  - Selector de **Tiempo de Análisis** (`10 seg.`, `15 seg.`, `30 seg.`, `60 seg.`, `90 seg.`, `120 seg.`, `Continuo`).
- **6 pestañas funcionales**:
  1. **Análisis General**: Espectro FFT dorado luminoso, medidores verticales L/R segmentados de 30 LEDs con peak-hold, 7 tarjetas de diagnóstico (Voz Principal, Graves, Medios, Agudos, Dinámica, Compresión, Estéreo) y tarjeta **Nuestro Consejo**.
  2. **Voz**: Monitor Mid/Side y métricas de *estimación* vocal (presencia central, relación Mid/Side, sibilancia 5–9 kHz y riesgo de enmascaramiento 200–500 Hz).
  3. **Frecuencias**: Espectro ampliado con superposición de bandas (Sub, Graves, Med-Graves, Medios, Presencia, Agudos), botón `Ver Mid / Side` y barras de energía relativa comparadas con el rango objetivo del modo musical.
  4. **Dinámica**: Pico máximo, True Peak (sobremuestreo 4×), RMS combinado, LUFS estimado (ponderación K BS.1770-4), Factor de Cresta, contador de clipping e historial temporal de RMS/Cresta.
  5. **Estéreo**: Vectorscopio / Goniómetro Lissajous en tiempo real, correlación de fase (`-1` a `+1`), anchura estéreo %, compatibilidad mono y balance L/R.
  6. **Informe**: Puntuación global, resumen por sección, puntos fuertes, problemas detectados, recomendaciones priorizadas y exportación real a **PDF** y **TXT** (sin dependencias externas).
- **Ventana totalmente redimensionable**: tamaño inicial `1200 × 800` (proporción 3:2), límites `840 × 560` hasta `2100 × 1400`, adaptación automática sin superposición de controles.

### Motor DSP Real y Seguro para Tiempo Real
- **Pasivo**: nunca altera el buffer de audio de salida.
- **Libre de bloqueos en el hilo de audio**: `processBlock()` solo escribe en un `juce::AbstractFifo` preasignado (sin memoria dinámica, sin mutexes, sin FFT en el hilo de audio).
- **FFT de 4096 puntos** con ventana Hann y solapamiento del 50 % sobre canales Stereo, Mid y Side con integración de potencia exacta por teorema de Parseval.
- **True Peak estimado (4×)** mediante interpolación cúbica Hermite / Catmull-Rom.
- **Ponderación K ITU-R BS.1770-4** parametrizada para cualquier frecuencia de muestreo (44.1 kHz, 48 kHz, 96 kHz, etc.).
- **Correlación estéreo, Mid/Side, balance L/R y compatibilidad mono**.
- **Detección de audio insuficiente**: si hay menos de 2 segundos de audio activo por encima de `-55 dBFS`, el plugin reporta *Análisis insuficiente* y no inventa resultados.

> **Nota técnica sobre estimación vocal**: a partir de una mezcla estéreo terminada no es posible aislar la voz de forma perfecta sin separación por IA. DOCTOR MIX estima la presencia vocal analizando la energía del canal central (**Mid**) entre `300 Hz – 4 kHz`, presencia (`2 – 5 kHz`) y sibilancia (`5 – 9 kHz`), y lo etiqueta explícitamente como **estimación**.

---

## Modos Musicales

Los modos musicales **nunca alteran las mediciones físicas**; únicamente ajustan los criterios de interpretación y recomendaciones:

- **Salsa Urbana**
- **Salsa Clásica**
- **Reggaetón**
- **Afrobeat**
- **Trap** *(referido como "Trampa" en traducciones literales; en producción musical en español se utiliza Trap)*
- **Detroit**
- **Pop**
- **General**

---

## Tecnologías y Versiones

- **Estándar C++**: C++17
- **Framework**: **JUCE `8.0.18-security`** (configurado mediante `FetchContent` en `CMakeLists.txt` o vía `-DJUCE_DIR=...`)
- **Build System**: CMake ≥ 3.22
- **Compilador Windows**: Visual Studio 2022 Community (MSVC x64)
- **Formato**: VST3 (y Standalone opcional)
- **Exportación PDF**: Generador vectorial PDF 1.4 propio en C++ puro (`Source/Reports/ReportGenerator.cpp`) con codificación `WinAnsiEncoding` para acentos y caracteres en español.
- **CI/CD**: GitHub Actions (`.github/workflows/build-windows.yml`)

---

## Estructura del Proyecto

```text
DOCTOR-MIX/
├── CMakeLists.txt
├── README.md
├── LICENSE
├── .gitignore
├── Source/
│   ├── PluginProcessor.h / .cpp
│   ├── PluginEditor.h / .cpp
│   ├── DSP/
│   │   ├── AudioAnalyzer.h / .cpp
│   │   ├── FFTAnalyzer.h / .cpp
│   │   ├── LevelAnalyzer.h / .cpp
│   │   ├── StereoAnalyzer.h / .cpp
│   │   └── DynamicAnalyzer.h / .cpp
│   ├── Analysis/
│   │   ├── FrequencyAnalysis.h / .cpp
│   │   ├── VocalAnalysis.h / .cpp
│   │   ├── MixDiagnostics.h / .cpp
│   │   └── RecommendationEngine.h / .cpp
│   ├── GUI/
│   │   ├── CustomLookAndFeel.h / .cpp
│   │   ├── HeaderComponent.h / .cpp
│   │   ├── NavigationTabs.h / .cpp
│   │   ├── SpectrumComponent.h / .cpp
│   │   ├── MeterComponent.h / .cpp
│   │   ├── AnalysisCards.h / .cpp
│   │   ├── DetailViews.h / .cpp
│   │   └── MainInterface.h / .cpp
│   ├── Reports/
│   │   └── ReportGenerator.h / .cpp
│   └── Utilities/
│       ├── Constants.h
│       └── ColorPalette.h
├── Tests/
│   └── DSPVerificationTests.cpp
├── Resources/
│   └── Images/
│       └── reference_ui.png    (Solo referencia visual; la GUI es 100% código nativo JUCE)
└── .github/
    └── workflows/
        └── build-windows.yml
```

---

## Compilación Automática en GitHub Actions (Recomendado)

1. Crea un repositorio en GitHub (por ejemplo `DOCTOR-MIX`) y sube todo el contenido de esta carpeta.
2. GitHub ejecutará automáticamente el flujo **`Build Windows VST3`** en `windows-latest` con Visual Studio 2022 x64:
   - Descarga y cachea **JUCE `8.0.18-security`**.
   - Configura CMake y compila en modo **Release**.
   - Genera **`DOCTOR MIX.vst3`**.
   - Ejecuta la suite de pruebas **`doctor_mix_tests`** (DSP, diagnósticos y exportación PDF).
   - Empaqueta el plugin como artefacto descargable.
3. Para descargar tu plugin compilado:
   - Abre la pestaña **Actions** en tu repositorio de GitHub.
   - Selecciona la ejecución más reciente con marca verde (✓).
   - En la sección **Artifacts**, descarga **`DOCTOR-MIX-VST3-Windows-x64`**.
   - Descomprime el archivo `.zip` para obtener la carpeta **`DOCTOR MIX.vst3`**.

---

## Compilación Local en Windows (Visual Studio 2022 Community)

Requisitos:
- **Visual Studio 2022 Community** con la carga de trabajo *Desarrollo para el escritorio con C++*.
- **CMake 3.22+** y **Git**.

Comandos en PowerShell dentro de `DOCTOR-MIX`:

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release -DDOCTOR_MIX_BUILD_TESTS=ON
cmake --build build --config Release --target DOCTOR_MIX_VST3 doctor_mix_tests --parallel
ctest --test-dir build -C Release --output-on-failure
```

El plugin compilado se generará en:

```text
build\DOCTOR_MIX_artefacts\Release\VST3\DOCTOR MIX.vst3
```

---

## Instalación en FL Studio (Windows 10 / Windows 11)

1. Copia la carpeta completa **`DOCTOR MIX.vst3`** en la ruta estándar de plugins VST3 de Windows:
   ```text
   C:\Program Files\Common Files\VST3\
   ```
   *(Acepta el aviso de permisos de administrador si Windows lo solicita).*
2. Abre **FL Studio**.
3. Ve a **Options → Manage plugins**.
4. Asegúrate de que `C:\Program Files\Common Files\VST3\` esté en la lista *Plugin search paths*.
5. Haz clic en **Find installed plugins** (deja activado *Verify plugins*).
6. Busca **`DOCTOR MIX`** (Vendor: `JL PRODUCIENDO`), marca la estrella ★ para añadirlo a favoritos.
7. Insértalo en el canal **Master** (u otro bus estéreo) en el último slot del Mixer para analizar tu mezcla.
8. Dale **Play** al coro o sección principal de tu tema y pulsa **ANALIZAR MEZCLA**.

---

## Limitaciones Conocidas (v1.0.0)

- La estimación de **Voz Principal** se basa en el análisis del campo central (**Mid**) entre `300 Hz – 4 kHz`; en mezclas instrumentales con metales, guitarras o pianos al centro puede confundir energía armónica con voz.
- El valor **LUFS Est. (K)** aplica la ponderación BS.1770-4 completa pero sin la doble compuerta absoluta/relativa completa de `-10 LU` para medición integrada certificada.
- El artefacto **`.vst3` para Windows** requiere compilarse en Windows (MSVC 2022), lo cual está completamente automatizado mediante `.github/workflows/build-windows.yml`. Este entorno Linux no genera binarios Windows `.vst3` nativos, por lo que no se incluye un `.vst3` ficticio.

---

© 2026 **JL PRODUCIENDO**. Todos los derechos reservados.
