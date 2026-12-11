# Guia de uso

Execute os comandos deste guia na raiz do repositório.

MVP Linux em C++20/Qt 6, com duas cenas Black Hole: **Procedural**, construída inteiramente por funções, e **Arte do anexo**, baseada na composição da arte ASCII fornecida. Ambas geram caracteres e filamentos orbitais em tempo real, com sombra estável.

Para abrir diretamente a arte animada e aplicá-la no Plasma:

```sh
./build/ascii-wallpapers --art --apply
```

`--art` seleciona a nova cena, paleta Âmbar, caracteres de 9 px, brilho 1,3× e velocidade 0,8×. `--apply` aplica ao abrir e mantém a interface disponível. A imagem-base está embutida no aplicativo/plugin; não depende do diretório de execução. O wallpaper é gerado quadro a quadro, sem vídeo pré-renderizado. O seletor **Cena** permite voltar ao procedural original.

## Iniciar automaticamente como serviço

Com o app compilado e o plugin instalado, feche a interface e execute, sem sudo:

```sh
bash scripts/install-user-service.sh
```

O instalador copia o executável para `~/.local/lib/ascii-wallpapers/` e instala a unidade `ascii-wallpapers.service` em `~/.config/systemd/user/`. O serviço começa imediatamente e a cada login no KDE, depois do Plasma, sem abrir janela. Usa os ajustes já salvos, reinicia após falhas e restaura o wallpaper anterior ao ser parado. Não requer manter este diretório de build ou ativar linger; precisa da sessão gráfica do usuário. Para atualizar o executável instalado, recompile e execute o instalador novamente.

```sh
systemctl --user status ascii-wallpapers.service
systemctl --user restart ascii-wallpapers.service
systemctl --user stop ascii-wallpapers.service
journalctl --user -u ascii-wallpapers.service -n 30
# Desativar a inicialização automática e parar agora:
systemctl --user disable --now ascii-wallpapers.service
```

Para mudar ajustes pela interface, pare o serviço, abra `./build/ascii-wallpapers`, ajuste e feche a janela; depois execute `systemctl --user start ascii-wallpapers.service`. O serviço usa `--service`, que não cria prévia nem janela e não altera as preferências ao iniciar.

## Build e execução

Dependências: CMake ≥ 3.22, compilador C++20, Qt 6 ≥ 6.4 com Widgets, Gui, Quick, Qml, DBus e Test. No Arch: `base-devel cmake qt6-base qt6-declarative`. Para aplicar: KDE Plasma **6** e `kpackagetool6` (pacote `kpackage`). Não requer downloads durante o build.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/ascii-wallpapers
```

Para habilitar **Aplicar wallpaper**, instale o plugin compilado, sem sudo:

```sh
kpackagetool6 --type Plasma/Wallpaper --install "$PWD/build/plasma"
```

Se já estiver instalado, use `--upgrade` no lugar de `--install`. Bibliotecas de plugins já carregadas podem permanecer em cache até entrar novamente na sessão Plasma. Recompile o plugin após atualizar o Qt do sistema.

A versão 0.3 usa o plugin `org.ascii.blackhole.genesis`, com módulo e classes nativas próprios, para carregar a formação inicial sem reiniciar o Plasma. Ao migrar de uma versão anterior, pare o serviço ou feche a instância anterior e instale este pacote com `--install`.

## Formação no login

O plugin aguarda o fim do splash do Plasma, inicia preto e forma a cena em 8 segundos. Um marcador em `$XDG_RUNTIME_DIR/ascii-wallpapers/`, identificado por `XDG_SESSION_ID`, compartilha o início entre as telas. Reiniciar o serviço ou recriar o wallpaper na mesma sessão preserva esse instante. Sem `XDG_SESSION_ID`, o identificador usa os displays Wayland/X11 disponíveis.

No fim da sessão gráfica, o serviço mantém o plugin configurado e o registro original de restauração para evitar exibir o slideshow antigo no próximo login. Ao iniciar novamente, o controlador adota esse estado. **Parar explicitamente o serviço com a sessão ativa** continua restaurando o wallpaper anterior.

`--replay-birth` repete a formação no wallpaper ativo, mesmo com o serviço em execução. `--birth-preview` abre a prévia com a formação; o botão **Prévia do nascimento** faz o mesmo na interface. A pausa e a velocidade zero congelam também a introdução. `birthDuration=0` desativa a formação; a duração permitida vai até 30 segundos.

A cena continua sendo o fundo nativo do Plasma, atrás dos aplicativos e dos ícones. O aplicativo não intercepta o login nem altera a autenticação do SDDM. O projeto rice fornece o fundo preto do greeter e desativa o splash com logo para essa sequência.

## Controles

- **Paleta / preset:** Monocromático ou Âmbar. Em Monocromático, todos os glifos usam a mesma cor; a rampa ` .:-=+*#%@` comunica a intensidade e o movimento.
- **Caracteres:** 8–28 px; **velocidade:** 0–3×; **brilho:** 0,2–2×; **FPS:** 10–60, padrão 30.
- **Pausar animação** congela a prévia e o wallpaper; **Retomar** continua sem saltar o intervalo pausado. Velocidade zero também preserva o quadro.
- **Aplicar wallpaper** usa as áreas de trabalho existentes do Plasma. **Interromper wallpaper** restaura o plugin anterior de cada área. Fechar o app também interrompe o wallpaper.

As preferências são salvas ao alterar os controles, via `QSettings`, normalmente em `~/.config/AsciiWallpapers/ascii-wallpapers.conf`. O estado temporário de restauração fica em `~/.config/AsciiWallpapers/ascii-wallpapers/desktop-restore.json`; ambos respeitam `XDG_CONFIG_HOME`.

Após SIGTERM/SIGINT o app encerra normalmente. Após queda de energia, SIGKILL ou crash, o plugin independente pode continuar ativo até reabrir o app. Para restaurar explicitamente:

```sh
./build/ascii-wallpapers --restore-desktop
```

## Compatibilidade e validação

Ambiente validado: **Arch Linux, KDE Plasma/KWin 6.8.4, Wayland, Qt 6.12.1**, duas áreas de trabalho. A prévia abriu no desktop real. Aplicar, trocar parâmetros, manter foco/clique em uma janela comum, minimizar/restaurar e interromper passaram. Os plugins de slideshow anteriores foram restaurados. O plugin é um [WallpaperItem nativo](https://api.kde.org/qml-org-kde-plasma-plasmoid-wallpaperitem.html), integrado pela [API de scripting do Plasma](https://develop.kde.org/docs/plasma/scripting/api/); não cria uma janela sobre o desktop e não captura mouse ou teclado.

Outros desktops (GNOME, wlroots etc.) têm somente prévia e uma mensagem ao tentar aplicar. Plasma/X11 não foi testado. O início automático é oferecido pelo serviço de usuário. Não há tray ou sincronização da fase entre monitores; a cena e o renderizador são os mesmos, mas cada superfície mantém seu relógio. Em múltiplas telas, os parâmetros são comuns e a grade se adapta a cada superfície. Escala fracionária/HiDPI não foi validada.

```sh
ctest --test-dir build --output-on-failure
# Opcional: altera o desktop temporariamente; feche o app antes.
./build/ascii-desktop-test
# Captura a interface após 3 segundos e encerra.
./build/ascii-wallpapers --capture artifacts/preview.png
```

Os testes verificam advecção coerente, pausa com pixels idênticos, velocidade, caracteres imprimíveis, sombra, redimensionamento, persistência ao recriar a janela e carregamento/renderização do plugin nativo. Geram capturas em `build/artifacts`. Médias de geração + raster em Release: aproximadamente **1,5 / 5,6 / 13,6 ms** em 640×360 / 1200×720 / 1920×1080, com caracteres de 13 px; não incluem a composição final do Plasma/GPU. Veja [relatório de validação](../VALIDATION.md) para o escopo exato.

## Estrutura

`Scene`/`BlackHole` e `ArtBlackHole` geram uma `Grid` reutilizável de células. `ArtBlackHole` reduz a imagem para uma máscara de emissão fixa e amostra essa máscara com interpolação; sobre ela, filamentos contínuos são transportados em coordenadas polares, mantendo a composição e a sombra estáveis. A rampa ASCII é calculada novamente a cada quadro. A paleta Âmbar preserva arcos claros e disco quente; Monocromático usa uma única cor.

`GridRenderer` compensa a proporção da fonte monoespaçada e desenha glifos em cache sobre uma imagem reutilizada. `Preview` e `AsciiView` usam as mesmas classes, escolhidas por `sceneFor`; `DesktopBackend` cuida apenas do Plasma e da restauração. Outras cenas podem implementar `Scene::generate` sem alterar o desenho da grade ou o backend. O campo procedural tem parâmetros fixos e usa tempo decorrido, independente do FPS.
