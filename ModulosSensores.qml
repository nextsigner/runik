import QtQuick
import QtSensors

// Este archivo no se muestra nunca. Está en qml.qrc solo para que
// androiddeployqt detecte "import QtSensors" y meta en el APK el
// plugin QML y el backend de sensores de Android, así las apps QML
// descargadas de GitHub (por ejemplo im1) pueden usar acelerómetro,
// brújula, giroscopio, etc.
Item {
    Accelerometer { }
    Compass { }
}
