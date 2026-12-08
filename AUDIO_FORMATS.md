# Workestra Teclas — Formatos de áudio e instrumentos

## Objetivo

O motor de áudio deverá permitir que cada camada A–F carregue instrumentos de diferentes fontes: samples de áudio, SoundFonts, instrumentos SFZ, plugins e bibliotecas Nord.

Este documento define requisitos e estratégia. A presença de um formato nesta lista não significa que o leitor já esteja implementado.

## Matriz de formatos

| Formato | Tipo | Estratégia planejada | Estado |
|---|---|---|---|
| WAV | Áudio/sample | Leitura e reprodução nativa, com suporte a regiões, loop, root key e mapeamento por nota/velocidade | Parcial — sampler simples, loop, root key e key range implementados; AIFF/FLAC/OGG também são lidos |
| SF2 | SoundFont 2 | Integrar um motor SoundFont, preferencialmente FluidSynth após avaliação de licença e compatibilidade | Planejado |
| SF3 | SoundFont 3 | Mesmo caminho do SF2, confirmando suporte a amostras comprimidas Ogg Vorbis no motor escolhido | Planejado |
| SFZ | Definição de instrumento multisample | Integrar um motor SFZ dedicado, por exemplo sfizz, após avaliação técnica e de licença | Planejado |
| NPNO (.npno) | Piano Library Nord | Investigar formato, estrutura de zonas e camadas de velocidade; desenvolver leitor/importador compatível se tecnicamente e legalmente viável | Pesquisa necessária |
| NSMP (.nsmp) | Nord Sample Library | Investigar decodificação e metadados de instrumento; leitor/importador dedicado | Pesquisa necessária |
| NSMP3 (.nsmp3) | Nord Sample Library geração 3 | Leitor/importador dedicado; preservar parâmetros e metadados disponíveis | Pesquisa necessária |
| NSMP4 (.nsmp4) | Nord Sample Library geração 4 | Leitor/importador dedicado; preservar parâmetros e metadados disponíveis | Pesquisa necessária |
| VST3 | Plugin de instrumento/efeito | Hospedagem de plugins via JUCE, com isolamento de falhas e gestão segura do ciclo de vida | Planejado |

## Esclarecimento sobre formatos Nord

- `.npno` identifica arquivos de piano da Nord Piano Library.
- `.nsmp`, `.nsmp3` e `.nsmp4` identificam instrumentos da Nord Sample Library em gerações diferentes.
- Esses arquivos não devem ser tratados como WAV renomeados.
- O suporte exige interpretar o contêiner, os dados de áudio, o mapeamento de notas/teclas, as zonas de velocidade e os parâmetros específicos existentes em cada geração.
- Arquivos de programa Nord (por exemplo, programas de Stage) são diferentes de arquivos de instrumento/sample. A primeira meta aqui é carregar os instrumentos, não importar programas completos de outros teclados.
- Não prometer compatibilidade integral antes de validar arquivos reais de cada geração e documentar limitações.

## Arquitetura do motor

Cada camada A–F deverá receber uma interface comum de instrumento, independentemente do formato de origem:

1. Carregador/validador do arquivo.
2. Decodificador ou adaptador específico do formato.
3. Representação interna normalizada do instrumento.
4. Mapeamento de nota, região, root key e velocidade.
5. Vozes de reprodução com pitch, envelope e loop quando aplicável.
6. Saída para efeitos da camada e barramento master.

O carregamento, análise de arquivos, decodificação inicial e alocação de memória devem ocorrer fora do callback de áudio. O callback deve apenas processar dados já preparados, sem operações de disco, bloqueios demorados ou alocações imprevisíveis.

## Estratégia de implementação

### Fase 1 — Base de áudio
- Implementar reprodução WAV com mapeamento por nota.
- Criar interface comum de instrumento e gerenciamento de vozes.
- Garantir seis instâncias/camadas independentes e controle de volume, pan, mute e solo.

### Fase 2 — Formatos abertos
- Integrar SF2/SF3.
- Integrar SFZ.
- Avaliar consumo de CPU, latência, licença e estabilidade no macOS 12.7 Intel.

### Fase 3 — Formatos Nord
- Reunir arquivos de teste legítimos de .npno, .nsmp, .nsmp3 e .nsmp4.
- Mapear cabeçalhos, versões, checksums, compressão e metadados.
- Avaliar bibliotecas de código aberto existentes e suas licenças.
- Implementar leitores separados por geração, com testes de regressão.
- Se algum formato não puder ser suportado de forma confiável, oferecer conversão/importação documentada em vez de simular compatibilidade.

### Fase 4 — Plugins
- Hospedar VST3 em processo de áudio.
- Fazer descoberta e carregamento de plugins fora do callback.
- Tratar falhas de plugins sem travar o aplicativo.

## Compatibilidade e licenças

A primeira plataforma permanece macOS 12.7 Monterey em Intel x86_64.

Antes de incorporar dependências, verificar:
- Licença e obrigações de distribuição.
- Compatibilidade com macOS 12.7 e Intel.
- Suporte a SF2/SF3/SFZ conforme necessário.
- Possibilidade de distribuição comercial.
- Proveniência e autorização dos arquivos Nord usados nos testes.

## Estado atual

A Fase 1 está implementada para áudio de arquivo único por camada: WAV, AIFF, FLAC e OGG são carregados via JUCE AudioFormatManager, reproduzidos com pitch/root key, loop, transposição e envelopes. O carregamento ocorre fora do callback de áudio e a troca de sample usa aposentadoria segura de ponteiros.

Ainda não implementados: múltiplas regiões por instrumento, camadas de velocidade, SF2, SF3, SFZ, formatos Nord e hospedagem VST3.
