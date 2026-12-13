# Instalação por usuário

Alvo: Arch Linux / KDE Plasma 6 / Wayland. Feche a interface antes de instalar.
Não use sudo. O instalador exige Python 3, `kpackagetool6`, D-Bus da sessão e
systemd de usuário. A prévia pode ser executada diretamente em outros desktops.

## Build ou pacote

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build -j
bash scripts/install.sh --build-dir build
~/.local/lib/ascii-wallpapers/ascii-wallpapers
```

Para um pacote de distribuição, extraia o tar.gz e execute `bash scripts/install.sh`
na pasta extraída. `distribution.json` registra arquitetura e Qt do build. Instale
as dependências de runtime correspondentes antes de executar. Binário e plugin
são verificados pelo instalador antes de qualquer mudança.

Cada versão fica em `~/.local/lib/ascii-wallpapers/<versão>`. O link `current`
seleciona a versão; o executável estável continua em
`~/.local/lib/ascii-wallpapers/ascii-wallpapers`. O plugin recebe um ID por versão
para evitar reutilizar código nativo antigo já carregado pelo Plasma. Não substitua
manualmente apenas o executável ou apenas o plugin.

## Autostart

Uma instalação nova não ativa autostart. Para optar por ele:

```sh
bash scripts/install.sh --build-dir build --autostart
systemctl --user status ascii-wallpapers.service
```

A unidade existente é reaproveitada, sem janela, ligada à sessão gráfica. Para
voltar ao app: `systemctl --user stop ascii-wallpapers.service`, depois abra o
executável. Para desativar e parar: reinstale com `--no-autostart`. A ausência de
ambas as opções em um upgrade preserva a escolha anterior. Não execute o serviço
e a interface simultaneamente: ambos usam o mesmo bloqueio da sessão.

## Upgrade e reinstalação

Execute o mesmo instalador com o build ou pacote novo. Ele para o controlador,
confirma a restauração por ID de área de trabalho, instala o par binário/plugin
e atualiza os links. Guarda cópias `.recovery-*` antes da transação. Preferências
são preservadas. Reinstalar os mesmos bytes é permitido; mudar código nativo de
uma versão já instalada requer incrementar a versão no CMake. Releases são
imutáveis, inclusive para evitar cache de bibliotecas do Plasma.

Uma falha de restauração bloqueia a remoção dos plugins antigos. Falhas posteriores
preservam cópias de recuperação e tentam restaurar a instalação anterior. Consulte
a saída do instalador; uma recuperação pendente deve ser resolvida antes de tentar
novamente. Não apague os arquivos `.recovery-*` nesse caso.

## Remoção e recuperação

```sh
bash scripts/uninstall.sh
```

A remoção para o serviço, restaura e confirma os desktops antes de remover o
plugin, a unidade e as versões instaladas. Preferências e cópias de recuperação
permanecem disponíveis. Uma falha mantém os arquivos necessários para outra tentativa.

O registro é `~/.config/AsciiWallpapers/ascii-wallpapers/desktop-restore.json`.
Ele contém IDs e plugins anteriores/aplicados; mudanças manuais de plugin são
preservadas. Áreas que desapareceram ficam pendentes, sem descartar o histórico.
Reconecte a área e tente:

```sh
~/.local/lib/ascii-wallpapers/ascii-wallpapers --restore-desktop
```

Se tiver certeza de que as áreas ausentes foram removidas permanentemente, use
`--restore-desktop --forget-missing`. Essa opção descarta somente entradas de
áreas ausentes. Nunca exclua o registro para contornar um erro de restauração.
Se os links estiverem quebrados, use o executável dentro de uma versão ou o
caminho de recuperação informado pelo instalador. Um plugin ativo sem registro
bloqueia remoção automática: escolha outro wallpaper no Plasma e tente novamente.
A restauração muda o ID do plugin; as configurações anteriores ficam armazenadas
pelo próprio Plasma. Não restaura configurações externas de outros programas.
