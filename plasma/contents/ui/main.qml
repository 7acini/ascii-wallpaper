import QtQuick
import org.kde.plasma.plasmoid
import "AsciiArt" as Ascii

WallpaperItem {
    id: root
    Ascii.AsciiView {
        anchors.fill: parent
        characterSize: root.configuration.CharacterSize
        speed: root.configuration.Speed
        brightness: root.configuration.Brightness
        colorPreset: root.configuration.Palette
        fps: root.configuration.Fps
        sceneIndex: root.configuration.Scene
    }
}
