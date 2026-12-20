# NOCTURN FX

A versão 0.2 apresenta fotografias reais por preset, miniaturas e controlos com acabamento metálico. Os créditos e as licenças estão em [ASSET_CREDITS.md](ASSET_CREDITS.md) e no ZIP de download.

Plugin de efeitos de áudio com 24 presets, interface colorida e processamento estéreo. A versão nativa usa JUCE e C++.

## Baixar para Windows

Baixe `NOCTURN-FX-Windows-x64.zip` em [Releases](https://github.com/lendariorafael/nocturn-fx/releases/latest).

1. Extraia o ZIP.
2. Copie a pasta **NOCTURN FX.vst3** completa para `C:\Program Files\Common Files\VST3`.
3. Abra sua DAW de 64 bits e faça uma nova varredura de plugins VST3.
4. Insira NOCTURN FX em uma faixa de áudio.

O pacote é para Windows x64. A compilação foi verificada no GitHub Actions. O funcionamento dentro de cada DAW ainda precisa ser testado.

## Controles

Selecione um preset na biblioteca. Ajuste mistura, drive, timbre, movimento e saída. O botão Bypass permite comparar o áudio original. O vocoder oferece acordes de portadora selecionáveis. Os parâmetros são salvos com a sessão da DAW.

Os efeitos de voz, formantes e reverberação invertida são implementações aproximadas. A versão inicial não recebe acordes MIDI ao vivo.

## Código e compilação

O código nativo está em `Source/`. `index.html` contém a versão de demonstração para navegador. Para compilar, instale CMake e Visual Studio com desenvolvimento para desktop C++ e execute:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target NocturnFX_VST3
```

O projeto baixa JUCE durante a configuração. Consulte os termos de licenciamento do [JUCE](https://juce.com/get-juce/) antes de redistribuir compilações.

## Presets

Telefone antigo, 8-bit, Underwater, rádio vintage, rádio da polícia, cassete, box, megaphone, Walkie-Talkie, Tremolo / Auto-Pan, Deep Voice / Monster, Chipmunk, Robot / Vocoder, Slapback Delay, Wash Out / Riser, Reverse Reverb, Plate Reverb, Guitar Amp, Phaser, Drum Crush, Stereo Chorus, Bass Resonance, Bit Glitch e Large Hall.
