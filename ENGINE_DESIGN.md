# Workestra Teclas — Projeto do motor de áudio

## Objetivo

Construir um motor de áudio de qualidade profissional para uso ao vivo, com baixa latência, estabilidade, polifonia e seis camadas independentes. A interface visual deve ser desacoplada do processamento de áudio para permitir uma aparência refinada sem comprometer o tempo real.

## Decisão de arquitetura

Usar JUCE como framework de aplicação, gerenciamento de dispositivos de áudio/MIDI e hospedagem VST3, combinado com um núcleo próprio em C++ para gerenciamento de camadas, vozes, samples, roteamento e DSP.

Não depender de um único sampler para todos os formatos.

## Pipeline

MIDI input → MIDI routing → Layer A–F → instrument/voice engine → layer DSP → layer gain/pan → master bus → CoreAudio output.

Cada camada deverá ter instrumento, zona de teclado, faixa de velocidade, transposição, volume, pan, mute, solo e efeitos independentes.

## Componentes

### I/O e sincronização
- JUCE AudioDeviceManager para seleção e gerenciamento de dispositivos e MIDI.
- CoreAudio como backend de áudio no macOS.
- Configurações selecionáveis de sample rate, buffer e canais.
- Medição de CPU, underruns/dropouts e latência estimada.
- Persistência das preferências de dispositivo, com fallback quando um dispositivo não estiver disponível.

### Núcleo próprio de vozes
- Gerenciador de vozes polifônicas com alocação previsível.
- Voice stealing configurável.
- Tratamento correto de Note On, Note Off, sustain e controles MIDI.
- Interpolação de alta qualidade e prevenção de clicks em mudanças de parâmetros.
- Pré-carregamento e streaming de samples, conforme tamanho e formato.
- Nenhuma operação de disco ou alocação imprevisível no callback de áudio.

### Adaptadores de instrumentos
- WAV: sampler próprio com regiões, root key, key range, velocity layers, loop e pitch.
- SF2/SF3: avaliar FluidSynth como engine/adaptador.
- SFZ: avaliar sfizz como engine/adaptador.
- VST3: hospedagem via JUCE AudioPluginFormatManager e AudioProcessor.
- NPNO, NSMP, NSMP3, NSMP4: leitores/importadores próprios ou biblioteca compatível, após investigação técnica e revisão de licença. Não assumir que sejam arquivos WAV renomeados.

### Efeitos e mixagem
- DSP por camada e no master.
- EQ, filtro, compressor, chorus, delay e reverb como etapas progressivas.
- Controles suavizados (parameter smoothing) para evitar clicks.
- Headroom interno e medição de pico/RMS.
- Limiter de segurança no master como opção, não como substituto de ganho correto.

## Regras de tempo real

O callback de áudio não pode:
- Abrir, ler ou escrever arquivos.
- Carregar plugins ou instrumentos.
- Alocar/liberar memória de forma imprevisível.
- Fazer varredura de diretórios.
- Esperar por mutexes ou locks potencialmente demorados.
- Atualizar componentes gráficos ou executar operações de UI.

Carregamento, análise, decodificação inicial e preparação de instrumentos ocorrem em threads de trabalho. Alterações de estado são entregues ao áudio por estruturas seguras para tempo real, com troca de snapshots/estados preparados.

## Metas iniciais de desempenho

Metas de engenharia a validar, não garantias:
- Operação em 44.1 kHz e 48 kHz.
- Buffers selecionáveis de 64, 128, 256 e 512 samples quando suportados pelo dispositivo.
- Testes de estabilidade em 64/128 samples antes de considerar pronto para palco.
- Seis camadas simultâneas com medição de CPU e contagem de vozes.
- Sem glitches audíveis durante mudanças de preset, troca de instrumento e controle MIDI; operações pesadas devem ser preparadas fora do callback.

## Interface visual e áudio

A interface deve ser independente do thread de áudio. Medidores, LEDs, formas de onda e animações devem receber dados de telemetria por snapshots atômicos ou mensagens assíncronas, sem bloquear o áudio.

O visual pode ser rico e detalhado; a renderização da interface não deve executar no callback de áudio nem disputar locks com ele.

## Compatibilidade inicial

- macOS 12.7 Monterey ou superior.
- Intel x86_64 como primeira arquitetura.
- JUCE e dependências precisam ser compiladas/testadas para o deployment target definido.
- Testar em hardware real e em diferentes interfaces CoreAudio antes de declarar a plataforma pronta.

## Estratégia de implementação

1. Motor de saída e dispositivo: áudio limpo, configuração e telemetria.
2. Sampler WAV: uma camada, depois seis camadas.
3. MIDI: roteamento, sustain, pitch bend, mod wheel e controles.
4. Mixagem: volume, pan, mute, solo e medidores.
5. SF2/SF3 e SFZ por adaptadores.
6. Efeitos e master bus.
7. Hospedagem VST3.
8. Pesquisa e suporte progressivo aos formatos Nord.
9. Testes de carga, estabilidade e latência.

## Estado

Documento de arquitetura planejada. Não significa que os componentes descritos já estejam implementados. A versão atual do aplicativo é apenas um esqueleto de interface e saída silenciosa.
