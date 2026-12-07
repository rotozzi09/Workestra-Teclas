# Análise de referência — ND Matrix 1

Data da análise: 2026-12-07  
Repositório consultado: https://github.com/ymatrix1/nd-matrix-1  
Versão/release observada: v0.1.9  
Finalidade: registrar ideias técnicas para avaliação no Workestra Teclas. Este documento não autoriza copiar código, assets, firmware, samples ou dados proprietários.

## 1. Contexto e diferenças de objetivo

O ND Matrix 1 é um emulador e toolkit orientado especificamente ao Nord Stage 4. Seu núcleo é um workspace Rust com DSP especializado, ferramentas de análise de presets/firmware e aplicações standalone/CLAP/VST3.

O Workestra Teclas é um workstation virtual de uso geral, planejado em C++ nativo com JUCE, seis camadas A–F, instrumentos em formatos variados, plugins VST3 e suporte multiplataforma. Portanto, a arquitetura e o código do ND Matrix não são uma substituição direta para nossa base JUCE.

## 2. Ideias que merecem ser incorporadas ao projeto

### 2.1 Segurança de tempo real
Adotar como regra explícita: nenhuma alocação dinâmica imprevisível, acesso a disco, carregamento de instrumentos/plugins, varredura, espera por locks demorados ou operação de interface dentro do callback de áudio. Preparar recursos em threads de trabalho e entregar estados prontos ao motor por mecanismos seguros para tempo real.

### 2.2 Gerenciamento de vozes e polifonia
Estudar e implementar um voice manager com pool pré-alocado, política previsível de voice stealing, prioridade para vozes em release/baixa energia e proteção de notas sustentadas. Medir polifonia por camada e no total.

### 2.3 Separação modular do DSP
Manter motores/adaptadores de instrumentos independentes e uma interface comum de voz/instrumento. Separar geração de som, roteamento, efeitos por camada e master bus. Isso permite trocar ou adicionar motores sem reescrever o mixer.

### 2.4 Roteamento MIDI e zonas
Adotar roteamento explícito por dispositivo de entrada, canal MIDI e camada; entrada Omni; canais independentes por camada; splits e zonas; filtros e transformações; MIDI Learn; sustain, pitch bend, modulation, expression e aftertouch; monitor MIDI e MIDI Panic.

### 2.5 Efeitos por camada e master
Manter cadeia de efeitos independente por camada, com ordem configurável quando aplicável, além de barramento master. Sincronização de tempo global pode alimentar delays, LFOs e arpeggiadores. Evitar compartilhar instâncias de efeito de forma que uma camada altere o estado de outra sem intenção explícita.

### 2.6 Testes de áudio e regressão
Criar ferramentas de renderização offline de sequências MIDI para WAV, comparação A/B, testes de estabilidade e testes de regressão. Usar sinais e presets de teste autorizados, comparar RMS, pico, duração, latência e diferenças espectrais. Testes determinísticos devem ser adotados quando a implementação permitir.

### 2.7 Telemetria
Expor snapshots não bloqueantes de CPU, contagem de vozes, clipping, underruns/dropouts, latência reportada e estado dos dispositivos. A interface poderá exibir esses dados sem tocar no callback.

## 3. O que não devemos importar como arquitetura principal

- Emulação específica dos processadores ARM/SHARC do Nord Stage 4.
- Organização fixa de três engines e sete camadas do Nord.
- Formatos binários de programas/backup Nord como formato nativo de projeto do Workestra.
- Recriação 1:1 da lógica de firmware ou do painel Nord.
- Dependência da stack Rust/egui/nih-plug em substituição à decisão atual C++/JUCE.

Esses elementos atendem ao objetivo especializado do ND Matrix e não são requisitos centrais do Workestra Teclas. O suporte a arquivos Nord no Workestra continua sujeito a investigação técnica e legal independente.

## 4. Licença e compatibilidade

O README e o arquivo LICENSE consultados identificam PolyForm Noncommercial License 1.0.0. Assim, não reutilizar código-fonte, trechos, assets ou derivados desse repositório no Workestra sem autorização/licença escrita adequada do titular. Ideias gerais de engenharia e requisitos funcionais foram registrados como referências, sem copiar implementação.

A release v0.1.9 lista build macOS arm64, não um build macOS Intel x86_64. O próprio aviso de release também informa que o plugin CLAP/VST3 ainda não foi verificado em DAWs de forma abrangente. Logo, não podemos tratar o projeto como base pronta para o nosso alvo inicial Intel/macOS 12.7.

## 5. Decisão para o Workestra Teclas

**Decisão: aproveitar conceitos de engenharia, não importar o código do ND Matrix.**

Prioridades que devem orientar o nosso desenvolvimento:
1. Segurança de tempo real e ausência de alocações no callback.
2. Voice manager e voice stealing previsíveis.
3. Roteamento MIDI por dispositivo/canal/camada.
4. Cadeias DSP por camada e master.
5. Renderização offline e testes A/B/regressão.
6. Telemetria de áudio e MIDI.

A implementação continuará em C++/JUCE, preservando a compatibilidade planejada com macOS Intel 12.7 e a futura versão Windows. Qualquer mudança de arquitetura deverá ser validada por protótipo, benchmark e teste antes de substituir a solução atual.

## Fontes consultadas
- README: https://github.com/ymatrix1/nd-matrix-1
- Arquitetura: https://github.com/ymatrix1/nd-matrix-1/blob/main/docs/ARCHITECTURE.md
- PRD: https://github.com/ymatrix1/nd-matrix-1/blob/main/docs/PRD.md
- MIDI: https://github.com/ymatrix1/nd-matrix-1/blob/main/docs/specs/midi-and-control.md
- Roadmap: https://github.com/ymatrix1/nd-matrix-1/blob/main/docs/ROADMAP.md
- Host compatibility: https://github.com/ymatrix1/nd-matrix-1/blob/main/docs/HOST_COMPATIBILITY.md
- License: https://github.com/ymatrix1/nd-matrix-1/blob/main/LICENSE
- Release v0.1.9: https://github.com/ymatrix1/nd-matrix-1/releases
