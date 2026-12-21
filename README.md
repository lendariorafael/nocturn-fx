# NOCTURN FX

Suite de 24 efeitos de áudio em C++ e JUCE para VST3 Windows x64.

## Instalação

Na execução aprovada de **Build Windows VST3**, descarregue o artefacto NOCTURN-FX-Windows-x64 e extraia o ZIP. Feche a DAW e copie a pasta completa **NOCTURN FX.vst3** para `C:\Program Files\Common Files\VST3`. Abra a DAW e atualize a lista de plugins VST3.

## Interface

A biblioteca permite pesquisar e filtrar por categoria. Cada efeito tem fotografia e miniatura próprias. A visualização mostra a forma de onda de saída. Os controlos incluem mistura, drive, timbre, movimento, saída, bypass e comparação A/B. O vocoder inclui seleção de acorde da portadora. A comparação A/B dura enquanto a janela estiver aberta.

## Som

Os efeitos de voz usam deslocamento de altura por grãos. O processamento inclui vocoder de 12 bandas, phaser, chorus, delay com realimentação, saturação, redução de resolução e reverberação. Reverse Reverb combina leitura reversa por grãos com reverberação. O caráter final deve ser avaliado por escuta na DAW.

## Compilação

Requer CMake, Visual Studio C++ e Python com Pillow. Antes de configurar, prepare as fotografias.

```powershell
python -m pip install "Pillow>=10,<12"
python Tools/prepare_artwork.py
cmake -S . -B build -A x64
cmake --build build --config Release --target NocturnFX_VST3 NocturnDspTests
ctest --test-dir build -C Release --output-on-failure
```

As fotografias são descarregadas apenas na preparação do build e incorporadas no VST3. O plugin funciona sem ligação à internet. Os créditos e licenças encontram-se em [Assets/preset-artwork.json](Assets/preset-artwork.json) e no ficheiro CREDITS.md incluído no ZIP. As fotografias adaptadas mantêm as respetivas licenças. O JUCE é obtido durante a configuração. Consulte os seus termos de licenciamento antes de distribuir.
