# MicModel Engine

Plugin VST3 (64-bit, Windows) de modelagem de microfones: transforma a resposta tonal de uma gravação feita com um microfone de origem para aproximar a sonoridade de um microfone de destino.

Exemplo: origem BM800, destino Neumann U87.

## Importante sobre o processamento

Este é um modelo de aproximação, não uma reprodução física exata de microfones reais. Dados documentados de fabricantes e aproximações desenvolvidas para o plugin são mantidos separados no banco de dados, identificados por campo de procedência.

Limitações de gravações mono: padrões polares são simulados apenas como ajuste tonal e de proximidade. Não é possível recuperar informação espacial de uma fonte mono.

## Compilar sem instalar nada localmente

1. Suba este repositório no GitHub.
2. Abra a aba **Actions** e execute o workflow **Build MicModel Engine** (ou faça um push na `main`).
3. Ao terminar, baixe o ZIP em **Artifacts**: `MicModelEngine-VST3-Windows-x64.zip`.
4. Descompacte e copie `MicModel Engine.vst3` para a pasta VST3 do seu sistema.

## Estrutura

- `src/core`: AudioProcessor e editor
- `src/database`: biblioteca de microfones
- `src/dsp`: modelagem espectral, proximidade, presença, harmônicos, padrões polares
- `src/presets`: gerenciamento de presets
- `tests`: testes automatizados
- `.github/workflows`: pipeline de build

## Status

- [x] Estrutura do repositório e CMake com JUCE 8.0.4 fixado
- [x] Workflow de build, testes e empacotamento em ZIP
- [x] Banco de microfones (24 modelos reais, sem ajustes tonais medidos ainda)
- [ ] DSP (espectral, proximidade, presença, harmônicos, polar)
- [x] AudioProcessor: parâmetros automatizáveis, bypass, dry/wet, compensação de volume, medidores
- [x] Presets: 11 categorias de fábrica, salvar, carregar, duplicar, excluir (XML)
- [~] Interface funcional (controles, presets, medidores). Visual premium e curva de resposta: pendentes
- [x] Testes automatizados escritos (banco, DSP, presets, persistência, blocos variados). Ainda não executados
- [ ] Primeira compilação validada no GitHub Actions

Os itens não marcados ainda não existem no repositório. Como o `CMakeLists.txt` já referencia esses arquivos, o build falhará até que sejam adicionados.
