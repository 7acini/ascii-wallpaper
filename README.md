# ASCII Wallpaper

**Wallpapers animados em ASCII, escritos em C++20 e Qt 6.**

Um buraco negro nasce sobre o fundo preto após o login e continua orbitando.
Caracteres, densidade e cor constroem a cena em tempo real.

**[▶ Veja o nascimento do Black Hole](docs/media/black-hole-birth.mp4)** ·
**[Instale por usuário, sem sudo](docs/INSTALL.md)**

[![Black Hole em âmbar e branco](docs/media/black-hole.gif)](docs/media/black-hole-birth.mp4)

## Cenas

- **Black Hole — Procedural**: disco inclinado, centro escuro e arcos luminosos.
- **Black Hole — Arte do anexo**: composição em âmbar e branco baseada na referência,
  com filamentos procedurais. [Vídeo da órbita](docs/media/black-hole.mp4).
- **Aurora**: cortinas de luz com dobras contínuas. O movimento também aparece
  na paleta monocromática pela posição e densidade dos caracteres.

A introdução do Black Hole ocorre uma vez por sessão, com relógio compartilhado
entre componentes do Plasma. **Prévia do nascimento** permite revê-la no app;
`--replay-birth` repete no wallpaper ativo. Aurora começa diretamente nas cortinas.
Instalações novas usam Black Hole Procedural; preferências antigas mantêm a variante.

## Experimentar e instalar

**Alvo do desktop:** Arch Linux, KDE Plasma 6 em Wayland. Em outros ambientes
Linux, a prévia funciona sem integração com o desktop. X11 não foi validado.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build -j
./build/ascii-wallpapers
# Instala executável e plugin da mesma versão. Não ativa autostart:
bash scripts/install.sh --build-dir build
~/.local/lib/ascii-wallpapers/ascii-wallpapers
```

No app, selecione a cena e clique em **Aplicar wallpaper**. Ajuste caracteres,
velocidade, brilho, paleta e FPS. Pausar suspende a geração de quadros; mudanças
visuais continuam atualizando a imagem. **Interromper wallpaper** restaura o fundo
anterior, preservando trocas manuais de wallpaper. Preferências são salvas localmente.

**Importar preset / Exportar preset** compartilham configurações em JSON.
Experimente [Aurora Boreal](presets/aurora-boreal.json) e
[Aurora Monocromática](presets/aurora-monochrome.json).

Autostart é uma escolha explícita: `bash scripts/install.sh --autostart`.
[Instalação, upgrade, remoção e recuperação](docs/INSTALL.md).

## Desenvolvimento

Requisitos de fonte: compilador C++20, CMake ≥ 3.22, Qt ≥ 6.4 (Gui, Widgets,
Quick, Qml e DBus). Qt Test é necessário somente com `BUILD_TESTING=ON`.
No Arch: `base-devel cmake qt6-base qt6-declarative ttf-dejavu python`; para instalar no
Plasma: `kpackage` e systemd de usuário. Usa a fonte monoespaçada do sistema; a CI instala DejaVu Sans Mono.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
python3 -m unittest discover -s tests -p 'test_*.py'
python3 tools/check_incremental.py build
cmake --build build --target dist
```

Versão atual: **0.4.1**. O pacote `build/dist/*.tar.gz` inclui executável, plugin,
instalador e presets. É um pacote Linux dinâmico: arquitetura correspondente,
Qt igual ou posterior à versão do build (registrada em `distribution.json`),
Plasma 6, KPackage e Python 3 são necessários; não inclui Qt nem garante
portabilidade entre distribuições. Os artefatos da CI são compilados no Arch.
Tags `v<versão do CMake>` geram o mesmo pacote e uma release pelo GitHub Actions.

A prévia e o plugin usam `Scene::generate()` e `GridRenderer` compartilhados.
[Como contribuir com uma cena ou preset](docs/CONTRIBUTING.md) ·
[Validação desta versão e medições](docs/VALIDATION-0.4.1.md).

## Licença

[MIT](LICENSE).
