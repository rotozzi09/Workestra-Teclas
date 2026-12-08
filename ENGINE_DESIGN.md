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

O MVP Fase 1 implementa o caminho principal: MIDI/teclado virtual → fila de eventos → seis camadas → vozes pré-alocadas → gain/pan → master com segurança → saída de áudio. O sampler carrega WAV, AIFF, FLAC e OGG fora do callback, troca samples com aposentadoria de ponteiros e mantém 64 vozes por camada.

A interpolação atual é linear. Ainda pendentes: interpolação de qualidade superior, DSP/efeitos por camada, streaming de samples muito grandes, múltiplas regiões e velocity layers, SF2/SF3, SFZ, VST3, MIDI Learn, persistência de setups e validação de desempenho em hardware macOS 12.7.


## Central de configuração de dispositivos

A configuração será implementada como subsistema próprio, usando JUCE AudioDeviceManager e abstrações de dispositivos MIDI, sem acoplar a lógica do motor à interface visual.

A central básica já existe na janela principal (seleção de saída, sample rate, buffer, entradas MIDI, latência e CPU). Os itens abaixo descrevem a evolução planejada.

### Gerenciamento de áudio
- Enumerar tipos e dispositivos de áudio; selecionar entradas/saídas e canais físicos.
- Configurar sample rate, buffer size e canais ativos somente entre os valores aceitos pelo driver/dispositivo.
- Manter separadas as rotas de entrada e saída quando o backend permitir.
- Expor latência reportada/estimada, CPU do callback e contadores de xrun/dropout quando disponíveis.
- Persistir setups nomeados e restaurá-los com fallback para dispositivo padrão se o anterior não existir.
- Reagir a mudanças de hardware e reconectar sem executar trabalho pesado no callback.
- macOS: backend CoreAudio. Windows: WASAPI e ASIO, respeitando a disponibilidade do driver e os requisitos/licenças do SDK ASIO.
- Bluetooth Audio é opcional e sujeito aos dispositivos expostos pelo sistema; sinalizar latência variável e não prometer baixa latência para palco.

### Gerenciamento MIDI
- Enumerar múltiplas entradas e saídas, habilitar/desabilitar portas e acompanhar conexão/desconexão.
- Aceitar controladores USB, DIN via interface, Bluetooth MIDI/BLE MIDI e portas virtuais conforme suporte do sistema.
- Roteamento configurável por dispositivo, canal MIDI e camada A–F; entrada Omni ou canais selecionados.
- Canais de transmissão independentes por camada e seleção de saída MIDI.
- MIDI Learn com mapeamento persistente de CC, notas e controles suportados.
- Filtros e transformações: transposição, oitava, faixa de notas, velocity, filtro de mensagens e MIDI Thru com prevenção de loops.
- Suporte a Note On/Off, sustain, pitch bend, mod wheel, expression, aftertouch, channel pressure e controles MIDI relevantes.
- Zonas e splits com key range e velocity range por camada.
- Monitor MIDI de diagnóstico e comando MIDI Panic/All Notes Off.
- MIDI Clock e sincronização/transport serão tratados como recursos configuráveis, com testes de compatibilidade por dispositivo.

### Perfis de palco

Cada perfil poderá guardar dispositivos selecionados, sample rate/buffer, canais de áudio, roteamento, entradas/saídas MIDI, canais, zonas, MIDI Learn e preferências de monitoramento. A restauração deverá validar a presença dos dispositivos antes de ativar as rotas e oferecer fallback claro quando necessário.

A interface de configuração será construída posteriormente sobre o layout visual fornecido pelo usuário. A camada de áudio/MIDI deverá expor estados e comandos sem depender das coordenadas ou dos componentes gráficos.
