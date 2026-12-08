# Workestra Teclas

Workstation virtual de teclas para apresentações ao vivo, em C++ nativo com JUCE.

## Estado atual — MVP Fase 1

A aplicação agora toca áudio de verdade, com uma primeira fatia funcional:

- Seis camadas independentes (A–F).
- Carregamento de samples WAV, AIFF, FLAC e OGG por camada.
- Reprodução polifônica com pool pré-alocado de 64 vozes por camada.
- Volume, pan, mute, solo, transposição, release e loop por camada.
- Root note, faixa de notas (split/zone) e canal MIDI por camada.
- Entrada MIDI de todos os dispositivos habilitados no sistema.
- Teclado virtual na tela para teste e execução sem controlador.
- Central Audio / MIDI com seleção de dispositivo, sample rate, buffer e entradas MIDI.
- Panic / All Notes Off.
- Telemetria de dispositivo, latência de saída, CPU e medidores por camada.

Ainda não fazem parte desta fase: SF2/SF3, SFZ, formatos Nord, hospedagem de plugins VST3, efeitos por camada, presets e perfis de palco. Esses itens continuam planejados.

## Plataforma

- macOS 12.7 Monterey ou superior, Intel x86_64, como alvo principal de produção.
- Windows é suportado para desenvolvimento e testes com MSVC + Windows SDK.
- JUCE 8.0.6 fixado no CMake para builds reproduzíveis.

## Estrutura

- `CMakeLists.txt`: configuração de build multiplataforma.
- `Source/Main.cpp`: entrada da aplicação JUCE.
- `Source/MainComponent.h/.cpp`: janela de performance, teclado e controles globais.
- `Source/Audio/AudioEngine.*`: engine, MIDI, mixagem e master.
- `Source/Audio/Layer.*`: camadas A–F, pool de vozes e parâmetros.
- `Source/Audio/Voice.h`: reprodução de sample, envelope, pitch e loop.
- `Source/Audio/SampleData.*`: carregamento de arquivos de áudio.
- `Source/Audio/MidiEventQueue.h`: fila MIDI sem alocação no callback de áudio.
- `Source/UI/LayerStrip.*`: controles visuais de cada camada.
- `ARCHITECTURE.md`, `ENGINE_DESIGN.md`, `AUDIO_FORMATS.md`: decisões e plano técnico.

## Compilar no macOS

Requisitos: Xcode Command Line Tools, CMake 3.22+ e Git.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

O CMake baixa o JUCE fixado na primeira configuração, portanto é necessária conexão com a internet nessa etapa. O bundle fica no diretório de artefatos gerado pelo JUCE, normalmente `build/WorkestraTeclas_artefacts/Release/Workestra Teclas.app`.

## Compilar no Windows

Requisitos: Visual Studio 2022 Build Tools com a carga de trabalho **Desktop development with C++**, Windows SDK, CMake 3.22+ e Git.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

O executável fica no diretório de artefatos gerado pelo JUCE, normalmente `build/WorkestraTeclas_artefacts/Release/Workestra Teclas.exe`.

## Como usar

1. Abra o aplicativo.
2. Clique em **Audio / MIDI** e selecione a saída de áudio, sample rate e buffer. O aplicativo habilita automaticamente as entradas MIDI disponíveis; ajuste-as nessa mesma janela.
3. Em cada camada, clique em **Load sample** e escolha um arquivo de áudio.
4. Ajuste **Root** para a nota original do sample. Sem isso, a afinação pode ficar deslocada.
5. Configure volume, pan, transposição, release, loop, mute, solo, canal MIDI e faixa de teclas.
6. Toque pelo controlador MIDI ou clique no teclado virtual.
7. Use **Panic** se alguma nota ficar presa.

## Limitações conhecidas

- O produto ainda não foi compilado/testado em um Mac real com macOS 12.7 nesta etapa.
- A validação feita até aqui cobriu a compilação dos fontes contra os headers do JUCE 8.0.6. O link final, a execução e os testes reais de áudio/MIDI devem ser feitos com Xcode ou Visual Studio.
- O layout visual definitivo será implementado a partir do material de referência fornecido, conforme `ARCHITECTURE.md`.
- A interface atual é funcional, não a recriação final do painel de referência.

## Licenças

Antes de distribuir o aplicativo, revisar as condições de licenciamento do JUCE e os requisitos aplicáveis ao suporte VST3.
