# Workestra Teclas — Arquitetura inicial

## Objetivo
Workstation virtual de teclas para apresentações ao vivo, com arquitetura nativa e suporte a instrumentos e plugins.

## Decisões do projeto
- Produto: Workestra Teclas.
- Repositório: rotozzi09/Workestra-Teclas.
- Primeira plataforma: macOS Intel.
- Arquitetura: C++ nativo com JUCE.
- Plugins externos: suporte a VST3.
- Interface: recriação fiel da referência visual APEX STAGE.
- Projeto independente dos repositórios Amostralab e Nord Stage 4.

## Fluxo de áudio planejado
MIDI de entrada → roteamento para camadas → instrumento de cada camada → efeitos por camada → volume e pan → barramento master → dispositivo de áudio.

O processamento em tempo real deverá evitar operações de disco, alocações de memória, varreduras de plugins e bloqueios demorados dentro do callback de áudio.

## Camadas
Seis camadas independentes (A–F), cada uma com instrumento, volume, pan, mute, solo e processamento próprio.

## Instrumentos e formatos
- Instrumentos nativos.
- SoundFonts SF2/SF3.
- Reprodução de samples.
- Plugins VST3.
- Avaliar suporte AU no macOS como extensão, sem substituir o requisito VST3.

## Recursos planejados
- Entrada MIDI.
- Divisões de teclado (splits) e configuração de zonas.
- Presets e gerenciamento de configurações.
- Efeitos por camada e master.
- Controles independentes por camada.

## Plataformas
1. macOS Intel — primeira plataforma.
2. Windows — etapa posterior.

## Critérios técnicos
- Priorizar estabilidade e baixa latência para uso ao vivo.
- Não executar I/O, busca de arquivos, carregamento de plugins ou operações potencialmente bloqueantes no callback de áudio.
- Validar licenças e requisitos de distribuição do JUCE, VST3 SDK e motores de SoundFont antes de distribuir builds.

## Estado
Este documento registra as decisões iniciais do projeto. Não representa uma implementação compilável nem confirma que os recursos listados já estejam implementados.
