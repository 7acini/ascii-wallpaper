# Validação local — 0.4.1

Executada em 13/12/2026, partindo de `48c85c9` da main, sem alterações locais
anteriores. Nenhuma tag, release ou alteração remota foi publicada. A CI foi
adicionada ao repositório, mas não executada no GitHub nesta sessão.

## Ambiente

Arch Linux x86_64, KDE Plasma 6 / KWin 6.8.4 em Wayland, Qt 6.12.1, GCC 16.2.1,
Intel Core i5-1135G7 (4 núcleos / 8 threads). Saída física eDP-1: 1920×1080 a
60 Hz, escala 1. O Plasma enumerou áreas 1 e 43, mas `kscreen-doctor -o` mostrou
somente uma saída conectada. Portanto duas áreas não significam dois monitores
físicos neste relatório.

## Verificações reproduzíveis

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build -j4
ctest --test-dir build --output-on-failure
python3 -m unittest discover -s tests -p 'test_*.py'
python3 tools/check_incremental.py build
cmake --build build --target dist
```

Resultados: CTest passou (26 casos QtTest, incluindo inicialização/finalização),
10 testes Python passaram; verificação incremental passou para alteração de QML,
adição e remoção de arquivo. O verificador restaura os arquivos-fonte ao terminar.
Builds separados com testes ON e OFF passaram, incluindo OFF configurado com
`-DCMAKE_DISABLE_FIND_PACKAGE_Qt6Test=TRUE` (Qt Test não é solicitado). O pacote
`ascii-wallpapers-0.4.1-linux-x86_64.tar.gz` foi gerado e extraído para inspeção.

Cobertura: geração coerente/determinística, silhueta, ASCII imprimível, variação
de velocidade, pausa com contagem real de gerações, invalidação visual, resize,
retomada, persistência entre processos, migração 0/1, Aurora pela seleção do app
via importação e pelo componente QML, presets inválidos e ida/volta. O relógio do
nascimento cobre pausa/replay, componentes recriados e uma superfície adicional.
Consultas assíncronas de splash cobrem serviço ausente, erro, timeout e ativo→inativo.
Respostas controladas de desktop cobrem aplicação parcial, falha de restauração,
mudança manual, área ausente, área nova e migração do registro antigo. Transações
de instalação cobrem par incompatível, reinstalação, upgrade, autostart explícito,
falhas de recuperação/remoção e rollback após falha tardia.

A prévia foi aberta em Wayland com Aurora e capturada pelo próprio app. Quadros
480×300 e 1920×1080 foram inspecionados em Aurora colorida e monocromática. Os testes
também mantêm artefatos do Black Hole/nascimento em `build/artifacts`.

## Renderização Full HD

```sh
QT_QPA_PLATFORM=offscreen ./build/ascii-benchmark
```

Release, fonte monoespaçada do sistema (Noto Sans Mono), glifos 9 px, nascimento concluído, 10 quadros de aquecimento e 120 amostras
por cena, instantes espaçados a 1/30 s. Médias por quadro em milissegundos:

| Cena | Geração | Rasterização | Total decorrido | CPU da thread |
|---|---:|---:|---:|---:|
| Black Hole Procedural | 21,37 | 0,41 | 22,45 | 22,42 |
| Black Hole Arte | 16,16 | 0,67 | 17,36 | 17,34 |
| Aurora | 12,25 | 0,63 | 13,35 | 13,34 |

`QElapsedTimer` mede geração (inclui nascimento quando aplicável), rasterização e
total. O total inclui preparação/fill/alocação; o cache já estava aquecido.
`CLOCK_THREAD_CPUTIME_ID` mede CPU de toda a chamada na thread. Esses números
**não incluem** upload de textura, composição do Qt Quick/KWin ou apresentação.
Não são percentis nem uma garantia de latência em outros hardwares.

## Sessão Plasma real, com autorização temporária

Foi preservada uma cópia da instalação 0.3, preferências, registro, pacotes e
unidade. A versão 0.4.1 foi instalada sem autostart, testada e removida. Ao final,
o binário/plugin antigos e os estados originais dos serviços foram restaurados,
com as áreas 1 e 43 novamente em `org.ascii.blackhole.genesis`.

```sh
./build/ascii-desktop-test --benchmark --desktop=1
./build/ascii-desktop-test --benchmark
./build/ascii-desktop-test
```

Amostragem de CPU de `plasmashell`: diferença de utime+stime em `/proc/<pid>/stat`,
dividida pelo tempo decorrido e `_SC_CLK_TCK`; 100% equivale a um núcleo. Espera de
1,5 s após cada alteração e janela de 4 s de amostragem; glifos 9 px, 30 FPS,
brilho 1,3, velocidade 1 ou zero, sem nascimento. O serviço de cores dinâmicas
foi temporariamente parado para evitar interferência de mudanças de paleta.

| Cena | Áreas selecionadas | Movimento | Pausa |
|---|---:|---:|---:|
| Black Hole Arte | 1 | 61,75% | 0,75% |
| Aurora | 1 | 53,75% | 0,75% |
| Black Hole Arte | 2 | 76,00% | 0,25% |
| Aurora | 2 | 59,24% | 0,75% |

As linhas de duas áreas são um teste de containments nesta sessão, **não um
benchmark de dois monitores físicos**. Há ruído de outras atividades do desktop;
as janelas de amostragem são curtas. O custo inclui todo `plasmashell`, não isola
a cena e não inclui a CPU/GPU do processo KWin. Não mede custo total de composição.

Aplicação/restauração confirmaram IDs; a janela de interação recebeu foco e um
clique, foi redimensionada, minimizada e restaurada. Atualização, pausa e adoção
do registro por um novo controlador passaram. O novo serviço iniciou sem janela;
a remoção confirmou restauração antes de excluir o plugin. Nenhum logout ou
hotplug foi realizado.

O teste real descobriu cache de módulo QML da versão anterior: o pacote 0.4.0
experimental não carregava `sceneId`. As amostras desse carregamento falho foram
descartadas. A correção versiona pacote, URI/diretório QML, nome da biblioteca e
namespace C++; 0.4.1 carregou efetivamente (biblioteca verificada no processo).

## Limites

Logout/login real, segundo monitor físico e hotplug continuam sem validação.
O comportamento de sessão é coberto por relógio e componentes simulados; isso
não substitui os testes físicos. Plasma/X11 e outros desktops não tiveram
integração validada. A prévia offscreen e Wayland funcionou. As falhas de D-Bus,
aplicação parcial e recuperação foram exercitadas por respostas controladas,
sem provocar falhas destrutivas na sessão do usuário.
