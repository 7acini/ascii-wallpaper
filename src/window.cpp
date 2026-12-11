#include "window.h"
#include "art_scene.h"
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QSpinBox>
#include <QVBoxLayout>
namespace ascii {
Preview::Preview(QWidget* parent):QWidget(parent) {
    setMinimumSize(300,240); setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    clock_.start(); timer_.setTimerType(Qt::PreciseTimer);
    connect(&timer_,&QTimer::timeout,this,&Preview::tick); timer_.start(34);
}
void Preview::setSettings(Settings s) {
    tick(); settings_=s; settings_.sanitize(); timer_.setInterval(static_cast<int>(std::ceil(1000.0/settings_.fps))); tick();
}
void Preview::setPaused(bool paused) { tick(); paused_=paused; }
void Preview::replayBirth() { birthActive_=true;birthElapsed_=0;last_=clock_.nsecsElapsed();tick(); }
void Preview::tick() {
    const auto now=clock_.nsecsElapsed();
    const double elapsed=(now-last_)/1e9;
    timeline_.advance(elapsed, paused_ ? 0 : settings_.speed);
    if(birthActive_ && !paused_ && settings_.speed>0)birthElapsed_+=elapsed;
    last_=now;
    QElapsedTimer work; work.start();
    const double progress=birthActive_ ? birthProgress(birthElapsed_,settings_.birthDuration) : 1;
    renderer_.render(sceneFor(settings_.scene), size(),timeline_.seconds(),settings_,progress);
    if(progress>=1)birthActive_=false;
    frameMs_=work.nsecsElapsed()/1e6; update();
}
void Preview::paintEvent(QPaintEvent*) {
    if(renderer_.frame().size()!=size()) tick();
    QPainter p(this); p.drawImage(QPoint(0,0),renderer_.frame());
}
Window::Window():settings_(Settings::load()) {
    setWindowTitle("ASCII Wallpapers · Black Hole"); resize(1180,870); setMinimumSize(820,820);
    setStyleSheet("QWidget{background:#10151e;color:#dde3ed;font-size:14px;}"
        "QLabel#title{font-size:27px;font-weight:600;} QLabel#muted{color:#8996aa;}"
        "QSpinBox,QDoubleSpinBox,QComboBox{background:#1d2735;border:1px solid #354257;border-radius:5px;padding:7px;}"
        "QPushButton{background:#253347;border:1px solid #40516b;border-radius:6px;padding:11px;}"
        "QPushButton:hover{background:#334762;} QPushButton:disabled{color:#647087;}"
        "QPushButton#apply{background:#d8a75e;color:#15120d;font-weight:600;border:0;} ");
    auto* outer=new QVBoxLayout(this); outer->setContentsMargins(24,20,24,18); outer->setSpacing(14);
    auto* header=new QHBoxLayout;
    auto* title=new QLabel("Black Hole"); title->setObjectName("title"); header->addWidget(title);
    header->addStretch(); auto* tag=new QLabel("ASCII / AO VIVO"); tag->setObjectName("muted"); header->addWidget(tag); outer->addLayout(header);
    auto* content=new QHBoxLayout; content->setSpacing(22); outer->addLayout(content,1);
    preview_=new Preview; preview_->setSettings(settings_); preview_->setObjectName("preview"); content->addWidget(preview_,1);
    auto* controls=new QWidget; controls->setFixedWidth(255); content->addWidget(controls);
    auto* side=new QVBoxLayout(controls); side->setContentsMargins(0,0,0,0); side->setSpacing(10);
    auto* label=new QLabel("UMA ÓRBITA EM CARACTERES"); label->setObjectName("muted"); side->addWidget(label);
    auto* form=new QFormLayout; form->setRowWrapPolicy(QFormLayout::WrapAllRows); form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow); form->setVerticalSpacing(5); side->addLayout(form);
    auto* scene=new QComboBox;scene->setObjectName("scene");scene->addItems({"Black Hole · Procedural","Black Hole · Arte do anexo"});scene->setCurrentIndex(settings_.scene);scene->setMinimumHeight(36);form->addRow("Cena",scene);
    auto* palette=new QComboBox; palette->setObjectName("palette"); palette->addItems({"Monocromático","Âmbar"}); palette->setCurrentIndex(settings_.palette); form->addRow("Paleta / preset",palette);
    auto* chars=new QSpinBox; chars->setObjectName("characters"); chars->setRange(8,28); chars->setSuffix(" px"); chars->setValue(settings_.characterSize); form->addRow("Tamanho dos caracteres",chars);
    auto* speed=new QDoubleSpinBox; speed->setObjectName("speed"); speed->setRange(0,3); speed->setSingleStep(.1); speed->setDecimals(1); speed->setSuffix(" ×"); speed->setValue(settings_.speed); form->addRow("Velocidade · 0 congela",speed);
    auto* brightness=new QDoubleSpinBox; brightness->setObjectName("brightness"); brightness->setRange(.2,2); brightness->setSingleStep(.1); brightness->setDecimals(1); brightness->setSuffix(" ×"); brightness->setValue(settings_.brightness); form->addRow("Brilho",brightness);
    auto* fps=new QSpinBox; fps->setObjectName("fps"); fps->setRange(10,60); fps->setSuffix(" FPS"); fps->setValue(settings_.fps); form->addRow("Limite de quadros",fps);
    for(auto* field: {static_cast<QWidget*>(palette),static_cast<QWidget*>(chars),static_cast<QWidget*>(speed),static_cast<QWidget*>(brightness),static_cast<QWidget*>(fps)}) {
        field->setMinimumHeight(36);field->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
    }
    side->addStretch();
    auto* birth=new QPushButton("Prévia do nascimento");birth->setObjectName("birth");side->addWidget(birth);
    connect(birth,&QPushButton::clicked,preview_,&Preview::replayBirth);
    auto* pause=new QPushButton("Pausar animação"); pause->setCheckable(true); side->addWidget(pause);
    auto* apply=new QPushButton("Aplicar wallpaper"); apply->setObjectName("apply"); side->addWidget(apply);
    stop_=new QPushButton("Interromper wallpaper"); stop_->setEnabled(false); side->addWidget(stop_);
    status_=new QLabel("Prévia ativa · "+backend_.environment()+"\nAs preferências são salvas automaticamente."); status_->setWordWrap(true); status_->setObjectName("muted"); outer->addWidget(status_);
    auto* stats=new QLabel; stats->setObjectName("muted"); outer->addWidget(stats);
    configTimer_.setSingleShot(true); configTimer_.setInterval(160);
    connect(&configTimer_,&QTimer::timeout,this,[this]{
        auto s=settings_; if(findChild<QPushButton*>("pause")->isChecked()) s.speed=0;
        const auto error=backend_.update(s); if(!error.isEmpty()) status_->setText(error);
    });
    pause->setObjectName("pause");
    connect(palette,&QComboBox::currentIndexChanged,this,[this](int v){settings_.palette=v;changed();});
    connect(scene,&QComboBox::currentIndexChanged,this,[this](int v){settings_.scene=v;changed();});
    connect(chars,&QSpinBox::valueChanged,this,[this](int v){settings_.characterSize=v;changed();});
    connect(speed,&QDoubleSpinBox::valueChanged,this,[this](double v){settings_.speed=v;changed();});
    connect(brightness,&QDoubleSpinBox::valueChanged,this,[this](double v){settings_.brightness=v;changed();});
    connect(fps,&QSpinBox::valueChanged,this,[this](int v){settings_.fps=v;changed();});
    connect(pause,&QPushButton::toggled,this,[this,pause](bool v){preview_->setPaused(v);pause->setText(v?"Retomar animação":"Pausar animação");configTimer_.start();});
    connect(apply,&QPushButton::clicked,this,[this]{applyWallpaper();});
    connect(stop_,&QPushButton::clicked,this,[this]{const auto error=backend_.stop();stop_->setEnabled(backend_.active());status_->setText(error.isEmpty()?"Wallpaper interrompido. Configuração anterior restaurada.":error);});
    connect(&statsTimer_,&QTimer::timeout,this,[this,stats]{stats->setText(QString("%1 × %2 células   ·   %3 ms / quadro   ·   %4 FPS alvo")
        .arg(preview_->grid().columns).arg(preview_->grid().rows).arg(preview_->frameMs(),0,'f',2).arg(settings_.fps));}); statsTimer_.start(500);
}
void Window::changed() { settings_.save(); preview_->setSettings(settings_); configTimer_.start(); }
bool Window::applyWallpaper() {
    auto s=settings_;if(findChild<QPushButton*>("pause")->isChecked())s.speed=0;
    const auto error=backend_.apply(s);stop_->setEnabled(backend_.active());
    status_->setText(error.isEmpty()?"Wallpaper aplicado no Plasma. Ícones e aplicativos continuam disponíveis. Fechar o app restaura o desktop.":error);
    return error.isEmpty();
}
}
