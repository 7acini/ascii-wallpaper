#include "genesis_view.h"
#include <QQmlExtensionPlugin>
namespace ASCII_QML_NAMESPACE {
class WallpaperPlugin : public QQmlExtensionPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlExtensionInterface_iid)
public:
    void registerTypes(const char* uri)override{qmlRegisterType<WallpaperView>(uri,1,0,"GenesisView");}
};
}
#include "qmlplugin.moc"
