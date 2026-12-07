# Workestra Teclas

Workstation virtual de teclas para apresentações ao vivo, em C++ nativo com JUCE.

## Plataforma inicial

- macOS 12.7 Monterey ou superior.
- Intel x86_64 como arquitetura inicial.
- JUCE 8.0.6 fixado no CMake para builds reproduzíveis.
- Hospedagem VST3 habilitada na configuração inicial.

## Estrutura

- `CMakeLists.txt`: configuração de build.
- `Source/Main.cpp`: entrada da aplicação JUCE.
- `Source/MainComponent.h/.cpp`: janela inicial e seis áreas de camada.
- `ARCHITECTURE.md`: decisões e arquitetura planejada.

## Requisitos de desenvolvimento

- macOS 12.7 ou superior para executar o produto.
- Xcode Command Line Tools / compilador Apple Clang.
- CMake 3.22 ou superior.
- Git.

## Compilar no Mac

Na raiz do repositório:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

O CMake baixa a versão JUCE fixada no projeto na primeira configuração. É necessária conexão com a internet nessa etapa.

O app gerado ficará dentro da pasta de build, no bundle `Workestra Teclas.app`.

## Estado atual

O repositório contém um esqueleto inicial de aplicação: janela nativa, seis identificadores visuais de camada e inicialização do dispositivo de áudio. O callback atual produz silêncio intencionalmente. Ainda não há instrumentos, processamento MIDI, carregamento de SoundFonts, efeitos ou interface final.

A compatibilidade mínima está configurada como macOS 12.7 e arquitetura Intel x86_64, mas ainda precisa ser compilada e testada em um Mac real com Monterey 12.7.

## Licenças

Antes de distribuir o aplicativo, revisar as condições de licenciamento do JUCE e os requisitos aplicáveis ao suporte VST3.
