# ASCII Wallpaper

**Papel de parede animado para desktop, renderizado com caracteres ASCII em C++.**

Silhuetas, luz e sombra ganham movimento conforme os caracteres mudam de
posição e densidade. A composição da cena continua visível enquanto a
animação acontece.

**[▶ Assistir à demonstração em vídeo — Full HD, 30 FPS, 12 segundos](docs/media/black-hole.mp4)**

[![Prévia animada do Black Hole em âmbar e branco; clique para abrir o vídeo](docs/media/black-hole.gif)](docs/media/black-hole.mp4)

## Primeira cena

**Black Hole** é um buraco negro com centro escuro, disco inclinado e arcos
luminosos. Filamentos percorrem o disco enquanto sua silhueta permanece no
lugar. Caracteres de densidades diferentes definem as áreas claras e escuras,
transmitindo o movimento também na paleta Monocromática.

Há duas composições: **Procedural**, construída por funções matemáticas, e
**Arte do anexo**, baseada em uma arte de referência com animação procedural.
Ambas são renderizadas em tempo real e oferecem as paletas **Monocromático**
e **Âmbar**. A demonstração mostra **Arte do anexo** em **Âmbar**, com o disco
em tons quentes e os arcos em branco. O vídeo foi gerado pelo renderizador do
projeto com caracteres de 9 px, brilho de 1,3× e velocidade de 0,8×.

### Nascimento após o login

Ao entrar no KDE, o wallpaper começa preto. Um núcleo e seus arcos crescem em
ASCII durante cerca de **8 segundos**, o disco se abre e a cena continua com
o movimento orbital normal. [Veja a formação em vídeo](docs/media/black-hole-birth.mp4).

A introdução roda uma vez por sessão e usa um relógio compartilhado entre as
telas. Reiniciar o serviço ou conectar outra tela não a repete. Para rever
no wallpaper ativo:

```sh
~/.local/lib/ascii-wallpapers/ascii-wallpapers --replay-birth
```

A interface também tem **Prévia do nascimento**. A duração pode ser ajustada
com `birthDuration` nas preferências; zero desativa a formação. A integração
com o fundo preto do SDDM está disponível no
[kde-plasma-rice](https://github.com/7acini/kde-plasma-rice).

## Como experimentar

**Ambiente testado:** Linux com KDE Plasma 6 em Wayland — Arch Linux,
KWin 6.8.4 e Qt 6.12.1. A aplicação como wallpaper usa um plugin nativo do
Plasma. Em outros desktops Linux, o MVP oferece somente a prévia;
Plasma/X11, Windows e macOS não foram validados.

1. Compile o projeto seguindo as instruções de [Desenvolvimento](#desenvolvimento).
2. Instale o plugin do Plasma, sem `sudo`:

   ```sh
   kpackagetool6 --type Plasma/Wallpaper --install "$PWD/build/plasma"
   ```

   Se já estiver instalado, use `--upgrade` no lugar de `--install`.

3. Abra o aplicativo, selecione a cena e clique em **Aplicar wallpaper**:

   ```sh
   ./build/ascii-wallpapers
   ```

Ajuste o tamanho dos caracteres, a velocidade, o brilho, a paleta e o limite
de FPS. As preferências são salvas automaticamente. **Pausar animação**
congela o quadro; **Interromper wallpaper** ou fechar o app restaura o fundo
anterior.

Para iniciar automaticamente ao entrar no KDE, feche o app e instale o
serviço de usuário:

```sh
bash scripts/install-user-service.sh
```

O serviço roda sem janela. Para pará-lo e abrir a interface novamente, use
`systemctl --user stop ascii-wallpapers.service`. Consulte o
[guia de uso](docs/USAGE.md) para gerenciar o serviço e recuperar o desktop.

## Desenvolvimento

O projeto usa **C++20**, **CMake** e **Qt 6**. A cena produz uma grade de
células, o renderizador converte intensidades em caracteres ASCII e o plugin
atualiza os quadros no desktop. A prévia e o wallpaper compartilham a mesma
cena e o mesmo renderizador.

**Requisitos:** compilador C++20, CMake ≥ 3.22 e Qt ≥ 6.4 com Gui, Widgets,
Quick, Qml, DBus e Test. Para aplicar no desktop, também são necessários
KDE Plasma 6 e `kpackagetool6`. No Arch Linux, os pacotes de desenvolvimento
são `base-devel`, `cmake`, `qt6-base`, `qt6-declarative` e `kpackage`.

```sh
git clone https://github.com/7acini/ascii-wallpaper.git
cd ascii-wallpaper
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/ascii-wallpapers
```

Para executar os testes:

```sh
ctest --test-dir build --output-on-failure
```

Os testes cobrem movimento, pausa, redimensionamento, persistência e o
renderizador nativo. Detalhes da arquitetura e dos comandos estão no
[guia de uso](docs/USAGE.md); o ambiente, as medições e os limites dos testes
estão no [relatório de validação](VALIDATION.md).

## Licença

Distribuído sob a [licença MIT](LICENSE).
