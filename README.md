# BRUNO TEIXEIRA EQ

Plugin VST3 de equalização para Windows, feito em C++ com JUCE e CMake. O processamento não depende da interface: o host e os controles da interface alteram os mesmos parâmetros de áudio.

## O que está implementado

- **Bass:** low shelf em 120 Hz, de -12 a +12 dB.
- **Mids:** filtro peaking em 1 kHz, Q = 0,707, de -12 a +12 dB.
- **Treble:** high shelf em 8 kHz, de -12 a +12 dB.
- **Output:** ganho final de -12 a +12 dB.
- **Bypass:** encaminha o sinal sem equalização nem ganho de saída.
- Interface com sliders rotativos e valores em dB.
- Analisador de espectro ao vivo sobreposto à curva de resposta do EQ; o espectro mostra o sinal de entrada antes do processamento.
- Clique com o botão direito no gráfico para inserir até oito bandas paramétricas extras. Arraste um ponto para ajustar ganho e frequência; clique com o botão direito sobre um ponto extra para removê-lo.
- Parâmetros salvos e restaurados pelo host.
- Entrada mono ou estéreo.

Os filtros usam as equações biquad de áudio digital (cookbook de Robert Bristow-Johnson). Os valores de frequência e Q são fixos nesta primeira versão; os controles independentes ajustam a quantidade de ganho ou atenuação de cada banda.

## Ferramentas e dependências

- Windows 10/11 x64.
- Visual Studio 2022 ou mais recente, com **Desenvolvimento para desktop com C++** e o Windows SDK.
- CMake 3.22 ou mais recente.
- JUCE 8.0.17-security. O CMake busca esta versão automaticamente na primeira configuração, ou pode usar uma cópia local através de `JUCE_SOURCE_DIR`.
- Um host VST3, como uma DAW, para carregar e ouvir o plugin.

Não é necessário instalar separadamente o VST3 SDK quando se usa o módulo VST3 fornecido pelo JUCE.

## Compilar no Windows

Abra o **Developer PowerShell for VS 2022** (ou um PowerShell comum, se o CMake encontrar o Visual Studio) na pasta deste projeto.

### Opção A: deixar o CMake obter o JUCE

Na primeira execução, é necessário acesso à internet para obter o JUCE. Na raiz do projeto:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target SimpleThreeBandEQ_VST3
```

Se estiver usando Visual Studio 2026, troque o gerador por `Visual Studio 18 2026`.

### Opção B: apontar para JUCE já existente

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DJUCE_SOURCE_DIR="C:/caminho/para/JUCE"
cmake --build build --config Release --target SimpleThreeBandEQ_VST3
```

O bundle deverá aparecer em `build/SimpleThreeBandEQ_artefacts/Release/VST3/BRUNO TEIXEIRA EQ.vst3`. No Windows, o host normalmente procura plugins instalados em `%LOCALAPPDATA%/Programs/Common/VST3` ou `C:/Program Files/Common Files/VST3`. Copie o bundle `.vst3` para um desses locais e peça ao host para reexaminar os plugins.

## Estrutura

```text
CMakeLists.txt
Source/
  PluginProcessor.h/.cpp  # parâmetros, biquads e processamento de áudio
  PluginEditor.h/.cpp     # interface e ligações dos controles
```

## Limites desta versão

Os filtros e os ganhos estão definidos como descrito acima; frequências e Q não são controles da interface. Não há analisador, medidor, presets próprios ou processamento adicional.

JUCE é distribuído sob licenças próprias (AGPLv3 ou licença comercial); escolha a licença adequada caso distribua o plugin. Consulte a [licença JUCE](https://juce.com/legal/juce-8-licence/).
