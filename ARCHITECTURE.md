# Workestra Teclas — Arquitetura inicial

## Objetivo
Workstation virtual de teclas para apresentações ao vivo, com arquitetura nativa e suporte a instrumentos e plugins.

## Decisões do projeto
- Produto: Workestra Teclas.
- Repositório: rotozzi09/Workestra-Teclas.
- Sistema mínimo: macOS 12.7 Monterey.
- Primeira arquitetura: Intel x86_64.
- Linguagem e arquitetura: C++ nativo com JUCE.
- Plugins externos: suporte a VST3.
- Interface: recriação fiel da referência visual APEX STAGE.
- Projeto independente dos repositórios Amostralab e Nord Stage 4.

## Compatibilidade macOS
- Deployment target obrigatório: macOS 12.7.
- Build inicial direcionado a Intel x86_64.
- Não utilizar APIs introduzidas após macOS 12.7 sem detecção de disponibilidade e alternativa compatível.
- Builds Apple Silicon/universal poderão ser adicionados em etapa posterior.
- A compatibilidade real deverá ser validada em máquina ou ambiente macOS 12.7; definir o deployment target não substitui esse teste.

## Fluxo de áudio planejado
MIDI de entrada → roteamento para camadas → instrumento de cada camada → efeitos por camada → volume e pan → barramento master → dispositivo de áudio.

O processamento em tempo real deverá evitar operações de disco, alocações de memória, varreduras de plugins e bloqueios demorados dentro do callback de áudio.

## Camadas
Seis camadas independentes (A–F), cada uma com instrumento, volume, pan, mute, solo e processamento próprio.

## Instrumentos e formatos
- Instrumentos nativos.
- SoundFonts SF2/SF3.
- Instrumentos SFZ.
- Reprodução de samples WAV.
- Compatibilidade planejada com bibliotecas Nord: .npno, .nsmp, .nsmp3 e .nsmp4, condicionada à implementação de leitores compatíveis e à revisão técnica/legal.
- Plugins VST3.
- Avaliar suporte AU no macOS como extensão, sem substituir o requisito VST3.
- Detalhamento dos formatos e estratégia de implementação em AUDIO_FORMATS.md.

## Recursos planejados
- Entrada MIDI.
- Divisões de teclado (splits) e configuração de zonas.
- Presets e gerenciamento de configurações.
- Efeitos por camada e master.
- Controles independentes por camada.

## Plataformas
1. macOS Intel — primeira plataforma, mínimo macOS 12.7.
2. Windows — etapa posterior.
3. Apple Silicon/universal — etapa posterior.

## Critérios técnicos
- Priorizar estabilidade e baixa latência para uso ao vivo.
- Não executar I/O, busca de arquivos, carregamento de plugins ou operações potencialmente bloqueantes no callback de áudio.
- Validar licenças e requisitos de distribuição do JUCE, VST3 SDK e motores de SoundFont antes de distribuir builds.
- Fixar versões de dependências para builds reproduzíveis.

## Estado
Este documento registra as decisões iniciais do projeto. A estrutura de compilação inicial será adicionada separadamente. Não representa uma implementação completa dos recursos planejados nem confirma compatibilidade validada em hardware macOS 12.7.


## Estratégia da interface visual

A interface definitiva será fornecida posteriormente pelo usuário por meio de um layout visual e seus arquivos de referência, que serão adicionados ao repositório. A implementação não deverá antecipar nem redesenhar esse layout.

Fluxo de trabalho:
1. Manter a estrutura inicial da aplicação nativa sem tratar a janela provisória como interface final.
2. Receber e versionar no repositório o layout aprovado e seus assets (imagens, fontes, ícones e demais recursos fornecidos).
3. A partir desse material, implementar a interface em código, reproduzindo as posições, dimensões, proporções e estados visuais dos botões, displays, indicadores, controles e áreas de menu.
4. Implementar a navegação dos menus e associar cada elemento visual à função correspondente do motor de áudio.
5. Validar redimensionamento, legibilidade, estados de interação e comportamento em uso ao vivo, preservando a fidelidade ao layout de referência.

As coordenadas e dimensões dos elementos deverão ser derivadas do layout fornecido, e não inventadas antes dele. Quando necessário, separar a camada visual da lógica de áudio para que mudanças de apresentação não comprometam o processamento em tempo real.
