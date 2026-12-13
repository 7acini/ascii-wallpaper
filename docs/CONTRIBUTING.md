# Cenas e presets

## Compartilhar um preset

Use **Exportar preset** no app e compartilhe o JSON. Quem receber usa **Importar
preset**. Não há código executável nem caminhos locais no formato. Exemplo completo:

```json
{
  "format": "ascii-wallpaper-preset",
  "version": 1,
  "scene": "aurora",
  "palette": "aurora",
  "characterSize": 9,
  "brightness": 1.1,
  "speed": 1.0,
  "fps": 30,
  "birthDuration": 0
}
```

Campos obrigatórios: formato/versão, cena, paleta, caracteres, brilho, velocidade e
FPS. `birthDuration` é opcional (8 por padrão). IDs de paleta: `monochrome`, `amber`,
`aurora`. Tamanho: 8–28; brilho: 0.2–2.0; velocidade: 0–3; FPS: 10–60; nascimento:
0–30 segundos. Confirme os limites em `preset.cpp`/`settings.cpp` ao evoluir o formato.
Versões desconhecidas e cenas ausentes são rejeitadas sem alterar as preferências.
Presets não substituem o formato interno de preferências nem a configuração Plasma.

## Exemplo completo de uma nova cena

Uma cena recebe uma grade já dimensionada, tempo em segundos, aspecto físico da
célula (largura/altura da fonte monoespaçada) e brilho. Preencha todas as células.
Não crie fontes, timers, janelas ou recursos por quadro na cena. Ela é compartilhada
pela prévia e pelo plugin. Um exemplo mínimo de ondas coerentes:

`src/waves.h`:

```cpp
#pragma once
#include "scene.h"
namespace ascii {
class Waves final : public Scene {
public:
    void generate(Grid&, double, double, double) const override;
};
}
```

`src/waves.cpp`:

```cpp
#include "waves.h"
#include <string_view>
namespace ascii {
void Waves::generate(Grid& grid, double time, double aspect, double brightness) const {
    constexpr std::string_view ramp=" .:-=+*#%@";
    const double scale=std::max(1, grid.rows);
    for(int y=0;y<grid.rows;++y)for(int x=0;x<grid.columns;++x) {
        const double u=(x-grid.columns*.5)*aspect/scale;
        const double v=(y-grid.rows*.5)/scale;
        const double ridge=.18*std::sin(u*5-time);
        const double light=std::clamp(std::exp(-std::pow((v-ridge)/.045,2))*brightness,0.,1.);
        auto& cell=grid.cells[size_t(y)*grid.columns+x];
        cell={};cell.intensity=float(light);cell.warmth=.5f;
        cell.glyph=ramp[size_t(light*(ramp.size()-1))];
    }
}
}
```

Adicione `src/waves.cpp` a `ascii_core` em `CMakeLists.txt`. Inclua `waves.h` no
registro e uma factory no namespace anônimo:

```cpp
const Scene& waves(){static Waves value;return value;}
// Nova entrada em entries[] de scenes():
// {"waves", "Ondas", waves, std::nullopt}
```

Use um ID estável e único. `std::nullopt` declara que a cena não possui nascimento.
Black Hole fornece `BirthProfile` com centro/raio da transformação existente; não
reutilize esse perfil sem verificar a composição. Os índices legados 0/1 convergem para `black-hole` desde a versão 0.4.2;
`black-hole-art` é apenas um alias de importação. Preserve essa migração ao
registrar uma nova cena. A interface lista o registro; presets e
plugin usam o ID, sem adicionar um novo seletor por índice.

Adicione um preset de exemplo e um teste no padrão `auroraComposition` que gere
janela pequena e Full HD, valide ASCII imprimível, determinismo para o mesmo tempo,
movimento entre instantes e congelamento em pausa. No teste `nativePauseAndAurora`,
crie um componente QML com o novo ID; no teste de presets importe pelo `Window` e
confirme a seleção. Confira visualmente quadros em monocromático: a densidade deve
transmitir movimento mesmo sem cores. Execute CTest, os testes Python e o verificador
incremental descritos no README. Testes que mudam o desktop são sempre explícitos:
`./build/ascii-desktop-test`; nunca fazem parte do CTest.

Para uma release, atualize a versão no CMake, faça um build limpo, gere `dist` e
valide a instalação/remoção. O pacote e o namespace QML recebem a mesma versão.
O fluxo de tags exige `v<versão>`; publicar tag/release é uma ação separada.
