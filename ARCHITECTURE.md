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
2. Windows — suporte de desenvolvimento e testes com MSVC.
3. Apple Silicon/universal — etapa posterior.

## Critérios técnicos
- Priorizar estabilidade e baixa latência para uso ao vivo.
- Não executar I/O, busca de arquivos, carregamento de plugins ou operações potencialmente bloqueantes no callback de áudio.
- Validar licenças e requisitos de distribuição do JUCE, VST3 SDK e motores de SoundFont antes de distribuir builds.
- Fixar versões de dependências para builds reproduzíveis.

## Estado
O MVP Fase 1 está implementado em código: build CMake com JUCE 8.0.6, seis camadas A–F, sampler de arquivos WAV/AIFF/FLAC/OGG, polifonia com 64 vozes por camada, volume/pan/mute/solo, transposição, root note, key range, canal MIDI, loop, release, teclado virtual, entrada MIDI e central básica de áudio/MIDI.

Ainda não estão implementados: SF2/SF3, SFZ, formatos Nord, hospedagem VST3, efeitos, presets, MIDI Learn, múltiplas regiões/velocity layers por instrumento e persistência de setups. A compilação real e a validação em hardware macOS 12.7 ainda precisam ser executadas em ambiente apropriado.


## Estratégia da interface visual

A interface definitiva será fornecida posteriormente pelo usuário por meio de um layout visual e seus arquivos de referência, que serão adicionados ao repositório. A implementação não deverá antecipar nem redesenhar esse layout.

Fluxo de trabalho:
1. Manter a estrutura inicial da aplicação nativa sem tratar a janela provisória como interface final.
2. Receber e versionar no repositório o layout aprovado e seus assets (imagens, fontes, ícones e demais recursos fornecidos).
3. A partir desse material, implementar a interface em código, reproduzindo as posições, dimensões, proporções e estados visuais dos botões, displays, indicadores, controles e áreas de menu.
4. Implementar a navegação dos menus e associar cada elemento visual à função correspondente do motor de áudio.
5. Validar redimensionamento, legibilidade, estados de interação e comportamento em uso ao vivo, preservando a fidelidade ao layout de referência.

As coordenadas e dimensões dos elementos deverão ser derivadas do layout fornecido, e não inventadas antes dele. Quando necessário, separar a camada visual da lógica de áudio para que mudanças de apresentação não comprometam o processamento em tempo real.


## Configuração profissional de áudio e MIDI

O aplicativo deverá oferecer uma central completa de configuração de dispositivos, separada da interface principal de performance.

### Áudio
- Enumerar, selecionar e monitorar dispositivos de entrada e saída disponíveis.
- Configurar dispositivo de entrada e saída, canais físicos ativos e roteamento dos canais para o master e entradas do aplicativo.
- Selecionar sample rate e tamanho de buffer entre os valores efetivamente oferecidos pelo dispositivo.
- Exibir latência estimada, uso de CPU, estado do dispositivo e indicadores de underrun/dropout quando disponíveis.
- Permitir salvar, nomear, recuperar e trocar configurações de áudio (setups), com recuperação segura quando um dispositivo não estiver conectado.
- Detectar conexão/desconexão e reconfigurar o áudio sem travar o motor.
- Suportar dispositivos integrados, USB, Thunderbolt e interfaces externas compatíveis com o sistema.
- No macOS, usar CoreAudio; no Windows, oferecer WASAPI e ASIO quando habilitado e disponível. ASIO é exclusivo da plataforma Windows no escopo deste projeto.
- Bluetooth de áudio poderá ser selecionado quando o sistema operacional o disponibilizar. Exibir aviso de latência e não o recomendar como saída principal para performance ao vivo crítica.

### MIDI
- Listar e permitir habilitar/desabilitar múltiplas entradas MIDI e selecionar saídas MIDI.
- Suportar controladores USB, MIDI DIN por interface, dispositivos Bluetooth MIDI/BLE MIDI e portas MIDI virtuais quando expostas pelo sistema.
- Configurar canal de entrada: Omni (todos), canal individual ou múltiplos canais conforme o roteamento.
- Configurar canal de transmissão por camada A–F, canal de saída e MIDI Thru com opções de filtro para evitar loops.
- Roteamento por dispositivo, canal e camada; filtros de notas e mensagens; transposição, oitava e faixa de notas.
- Aprendizado MIDI (MIDI Learn) para mapear controles físicos a parâmetros, com edição, remoção e persistência dos mapeamentos.
- Tratar Note On/Off, sustain, sostenuto quando aplicável, pitch bend, modulation, expression, volume, pan, aftertouch, channel pressure, poly aftertouch e mensagens de controle relevantes.
- Configurar zonas/splits, faixas de teclas e velocity, permitindo que cada controlador ou canal acione camadas específicas.
- Monitor MIDI para visualizar dispositivo, canal, tipo de mensagem, nota/CC e atividade em tempo real.
- Opções de MIDI Clock, sincronização e envio/recepção de transporte serão avaliadas e implementadas sem bloquear o processamento de áudio.
- Botão de emergência MIDI Panic / All Notes Off para notas presas.

### Perfis e confiabilidade ao vivo
- Salvar perfis completos por palco, controlador ou interface, incluindo dispositivo, canais, roteamentos e mapeamentos.
- Permitir troca de perfil com validação prévia e recuperação em caso de dispositivo ausente.
- Não executar varreduras, abertura de dispositivos, diálogos ou operações bloqueantes no callback de áudio.
- Diferenciar claramente recursos suportados pelo sistema operacional, pelo driver e pelo hardware conectado.

A versão atual oferece uma central básica com seleção de dispositivo de saída, sample rate, buffer, entradas MIDI, latência e CPU. Os demais itens desta seção continuam planejados.
