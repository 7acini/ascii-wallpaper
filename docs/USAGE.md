# Uso

Veja [instalação, serviço e recuperação](INSTALL.md) para gerenciar o desktop.

A interface abre a prévia imediatamente. Selecione Black Hole ou Aurora. Tamanho dos caracteres recalcula a grade;
paleta e brilho atualizam a imagem. Velocidade zero ou Pausar interrompem a
geração periódica e preservam a fase. Retomar não acumula tempo da pausa.
O limite padrão é 30 FPS (10–60); não garante atingir o limite em todo hardware.

Importar/Exportar preset usa JSON versionado. Uma importação inválida mostra o
motivo e preserva todas as preferências anteriores. As preferências normais são
salvas automaticamente em `~/.config/AsciiWallpapers/ascii-wallpapers.conf`.

Aplicar usa o plugin nativo do Plasma, atrás das janelas e ícones. Interromper
restaura o plugin anterior. Fechar a interface interrompe também; o serviço mantém
o wallpaper entre recriações do controlador e adota o registro ao iniciar.
`--restore-desktop` permite recuperar sem interface; `--replay-birth` repete a
introdução do Black Hole nas áreas ativas. Aurora não possui introdução.

A versão do executável e o ID do plugin podem ser consultados sem interface com
`--version` e `--installation-info`. Alterações em QML são copiadas automaticamente
para `build/plasma` em todo build, mas a instalação do pacote deve ser atualizada
pelo instalador.

Na versão 0.4.2, a variante Procedural foi retirada da seleção. Os índices antigos
0/1 e o ID `black-hole-art` migram para `black-hole`, agora o único Black Hole.
Presets exportados usam o ID canônico; presets antigos continuam importáveis.
