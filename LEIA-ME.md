# Gv Tune Lite — Green View Records

Plugin de afinação automática no estilo "efeito T-Pain", com poucos controles.
Formato: **VST3** (Windows). Visual: Studio White (branco e verde) + fonte Michroma.

## Controles

| Controle | O que faz |
|---|---|
| **KEY** | Tom da música (C até B) |
| **SCALE** | Major, Minor ou Chromatic (todas as notas) |
| **TUNE** | 0 = correção suave e natural · 100 = efeito robótico instantâneo (padrão 85) |
| **MIX** | Mistura voz original / voz afinada (padrão 100%) |
| **NOTA** | Mostra a nota cantada e a nota para onde está sendo corrigida |

Dicas: duplo clique em um knob volta ao valor padrão. A janela pode ser
redimensionada pelo canto. Para o efeito robótico clássico, use TUNE em 100.
O plugin funciona com voz solo (uma nota por vez), como todo auto-tune.
Latência: 20 ms (o FL Studio, Ableton etc. compensam sozinhos).

## Como gerar o arquivo .vst3 no Windows

### Opção 1 — no seu PC
1. Instale o **Visual Studio 2022 Community** (grátis) marcando
   "Desenvolvimento para desktop com C++".
2. Instale o **CMake** (cmake.org) e o **Git** (git-scm.com).
3. Dê dois cliques em `build_windows.bat`. Na primeira vez ele baixa o JUCE
   (precisa de internet) e leva alguns minutos.
4. Copie a pasta `build\GvTuneLite_artefacts\Release\VST3\Gv Tune Lite.vst3`
   para `C:\Program Files\Common Files\VST3\`.
5. Abra sua DAW e faça uma nova busca de plugins. Ele aparece como
   **Gv Tune Lite**, fabricante **Green View Records**.

### Opção 2 — sem instalar nada (GitHub)
Envie esta pasta para um repositório no GitHub. A ação em
`.github/workflows/build-windows.yml` compila sozinha; o `.vst3` fica para
baixar na aba **Actions** › última execução › **Artifacts**.

## Licenças
- JUCE: gratuito para uso pessoal/pequenas empresas pela licença JUCE Starter
  (ou AGPLv3). Para vender o plugin, confira juce.com/get-juce.
- Fonte Michroma: SIL Open Font License (ver `Resources/OFL.txt`).
