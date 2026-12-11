# Validação — 11/12/2026

Atualização 0.3: formação inicial de 8 segundos, módulo `AsciiGenesis` e classes nativas com nomes exclusivos. Os testes verificam preto absoluto no primeiro quadro, crescimento da composição, igualdade pixel a pixel com o render normal ao concluir, pausa, marcador compartilhado entre monitores, persistência após recriar o controlador e nova introdução para outra sessão. O teste nativo QML verifica o preto inicial e a conclusão da formação. CTest: 13 resultados QtTest passaram.

Na sessão real Plasma 6.8.4/Wayland, o teste explícito `ascii-desktop-test --lifecycle-only` adotou o registro persistido e restaurou o wallpaper anterior. Capturas do desktop após `--replay-birth`, em 0,2 / 2,5 / 5 / 8,5 segundos, confirmaram o crescimento até a cena atual. A primeira tentativa de teste completo de foco não obteve foco na janela enquanto a autenticação do SDDM aguardava; esse teste não foi contado como aprovado nesta atualização. A verificação visual e de ciclo do novo recurso foi feita pelas capturas e pelo teste específico sem janela.

O SDDM foi configurado com imagem preta; não foi feito logout ou reboot durante a validação. A sequência completa de uma nova autenticação deve ser conferida na próxima entrada do usuário. O marcador por sessão e a decisão de preservar o plugin ao encerrar a sessão foram implementados sem finalizar a sessão de trabalho atual.

Serviço de usuário: modo `--service` implementado com `QCoreApplication`, sem janela ou conexão Qt à tela. Unidade validada com `systemd-analyze --user verify` e instalador com `bash -n`. Build/CTest passaram. Serviço instalado, habilitado em `plasma-workspace.target` e iniciado na sessão atual. Teste real: parar restaurou os plugins anteriores e removeu o registro temporário; iniciar reaplicou a arte; SIGKILL simulou falha e o systemd reiniciou o processo após 5 segundos (`NRestarts=1`), preservando a configuração original de restauração. Estado final: `enabled`, `active (running)`, wallpaper ativo nas duas áreas. Não foi reiniciada a máquina nem encerrada a sessão durante a validação; a inicialização no próximo login está configurada pela dependência do target Plasma.

Atualização 0.2: nova cena **Arte do anexo**, com composição da arte estática embutida e filamentos procedurais animados. Testes adicionados: recurso embutido válido, imagem congelada idêntica, movimento ao retomar, centro escuro, caracteres imprimíveis e ambas as paletas em 640×360 e 1920×1080. Seleção da cena persiste inclusive na leitura por outro processo. O teste do plugin QML agora executa a nova cena. Medição final em Full HD, caracteres de 9 px: aproximadamente 18,1 ms de geração + raster CPU por quadro. CTest: 9 resultados QtTest passaram, sem falhas. O teste de desktop foi repetido com esta cena: foco=1, clique=1, atualização/pausa/restauração sem erros; o Plasma não registrou erros de carregamento. Ao concluir o teste, a arte foi reaplicada a pedido do usuário, mantendo o app aberto.

Build Release com GCC 16.2.1, Qt 6.12.1 e CMake; sem dependências obtidas pela rede. CTest: todos os casos passaram (8 resultados QtTest contando preparação e encerramento).

| Verificação | Evidência / escopo |
| --- | --- |
| Movimento coerente | Um ponto material seguido com a velocidade angular mantém a intensidade em quatro raios e três ângulos. Quadros consecutivos mudam os glifos; monocromático não depende de variação de cor. |
| Pausa | Timeline não avança; prévia e plugin nativo produzem imagens idênticas durante velocidade zero. Retomar a 2× muda o quadro. |
| Silhueta e grade | Centro escuro e caracteres ASCII imprimíveis em 640×360, 1200×720 e 1920×1080. Capturas inspecionadas mostram arco superior, arco inferior e faixa frontal inclinada. |
| Interface | Prévia executada no Wayland real e capturada. Layout inspecionado em 820×700 e 1180×760; controles legíveis. |
| Preferências | Alterados os cinco controles, destruída a janela e criada outra; valores restaurados via QSettings. Um segundo processo leu os mesmos valores do arquivo em disco. |
| Plugin | Carregamento da biblioteca QML compilada, geração, congelamento e retomada testados em processo isolado. |
| Desktop | Backend aplicado no Plasma real, janela comum com foco e clique QtTest, redimensionamento, minimizar/restaurar, atualização de parâmetros, pausa e restauração. Resultado: `Foco=1 cliques=1 atualizar= pausar= restaurar=` / `PASS`. |
| Restauração | IDs de áreas 1 e 43 retornaram a `org.kde.slideshow`. Os grupos de configuração dos plugins anteriores não são sobrescritos. |

Os cliques do teste são eventos QtTest sobre a janela de prova, com foco real confirmado pelo compositor. Não foi feita uma auditoria manual de arrastar ícones ou de todos os atalhos do Plasma. A integração usa a superfície de wallpaper do próprio Plasma, sem adicionar janelas, input handlers, alterações de stacking ou mudanças globais na configuração do compositor.

Tempos médios de 60 quadros, caracteres de 13 px, Release, geração + raster CPU: 640×360 ≈ 1,5 ms; 1200×720 ≈ 5,6 ms; 1920×1080 ≈ 13,6 ms. A UI mostra a duração de seu último quadro; a transferência/composição do QQuickPaintedItem pelo Plasma não integra essas médias. O timer usa intervalo arredondado para cima (30 FPS → 34 ms) para respeitar o limite solicitado.

A fase entre prévia e desktop não é sincronizada. Quedas abruptas deixam um registro de restauração para a próxima abertura. Não foram testados outros compositores, Plasma/X11, escala fracionária, suspend/resume ou desconexão de monitores. As imagens de referência não estavam presentes no diretório.
