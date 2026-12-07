import QtQuick
import QtPositioning

// Este archivo no se muestra nunca. Está en qml.qrc solo para que
// androiddeployqt detecte "import QtPositioning" y meta en el APK el
// plugin QML y el backend de GPS de Android, así las apps QML
// descargadas de GitHub (por ejemplo ubi) pueden usar PositionSource.
Item {
    PositionSource { active: false }
}
