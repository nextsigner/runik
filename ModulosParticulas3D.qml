import QtQuick
import QtQuick3D
import QtQuick3D.Particles3D

// Este archivo no se muestra nunca. Está en qml.qrc solo para que
// androiddeployqt detecte "import QtQuick3D.Particles3D" y meta en el APK el
// plugin QML de partículas 3D, así las apps QML descargadas de GitHub pueden
// usar ParticleSystem3D, ParticleEmitter3D, SpriteParticle3D, Gravity3D, etc.
// (por ejemplo turf: polvo de los caballos, humo y chispas de los autos).
Item {
    View3D {
        Node {
            ParticleSystem3D {
                SpriteParticle3D { id: particula; maxAmount: 1 }
                ParticleEmitter3D { particle: particula; emitRate: 0 }
                Gravity3D { }
            }
        }
    }
}
