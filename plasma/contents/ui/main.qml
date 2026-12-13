import QtQuick
import org.kde.plasma.plasmoid
import "AsciiGenesis" as Ascii

WallpaperItem {
    id: root
    Ascii.GenesisView {
        anchors.fill: parent
        characterSize: root.configuration.CharacterSize
        speed: root.configuration.Speed
        brightness: root.configuration.Brightness
        colorPreset: root.configuration.Palette
        fps: root.configuration.Fps
        sceneId: root.configuration.SceneId || (root.configuration.Scene === 1 ? "black-hole-art" : "black-hole")
        birthDuration: root.configuration.BirthDuration
        birthReplay: root.configuration.BirthReplay
    }
}
