import QtQuick
import QtTextToSpeech

// Este archivo no se muestra nunca. Está en qml.qrc solo para que
// androiddeployqt detecte "import QtTextToSpeech" y meta en el APK el
// plugin QML y el motor de voz de Android, así las apps QML descargadas
// de GitHub (por ejemplo runik-tts) pueden usar TextToSpeech.
Item {
    TextToSpeech { }
}
