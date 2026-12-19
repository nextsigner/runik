package org.unikode.runik;

import android.Manifest;
import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.media.projection.MediaProjectionConfig;
import android.media.projection.MediaProjectionManager;
import android.os.Build;
import android.os.Bundle;

// Pantalla transparente que le muestra a la persona el cartel de Android para capturar la pantalla.
// La abre Captura.pedir(). Hay una por cada ranura de Runik, porque cada una corre en su proceso.
public class CapturaPermiso extends Activity
{
    public static class Inst2 extends CapturaPermiso { }
    public static class Inst3 extends CapturaPermiso { }

    @Override
    protected void onCreate(Bundle b)
    {
        super.onCreate(b);
        if (b != null)
            return;     // Android la recreó: la respuesta llega igual
        // La notificación tiene los botones para ocultar la pantalla y detener. Si dice que no, se sigue igual.
        if (Build.VERSION.SDK_INT >= 33
                && checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED)
            requestPermissions(new String[] { Manifest.permission.POST_NOTIFICATIONS }, 1);
        else
            pedir();
    }

    @Override
    public void onRequestPermissionsResult(int pedido, String[] permisos, int[] respuestas)
    {
        pedir();
    }

    private void pedir()
    {
        try {
            MediaProjectionManager m = (MediaProjectionManager) getSystemService(Context.MEDIA_PROJECTION_SERVICE);
            // Desde Android 14 se puede elegir una sola aplicación: se pide la pantalla completa
            Intent i = Build.VERSION.SDK_INT >= 34
                    ? m.createScreenCaptureIntent(MediaProjectionConfig.createConfigForDefaultDisplay())
                    : m.createScreenCaptureIntent();
            startActivityForResult(i, 2);
        } catch (Throwable e) {
            Captura.fallar("Este equipo no permite capturar la pantalla");
            finish();
        }
    }

    @Override
    protected void onActivityResult(int pedido, int respuesta, Intent datos)
    {
        if (respuesta == RESULT_OK && datos != null)
            Captura.empezar(this, respuesta, datos);
        else
            Captura.fallar("No se dio permiso para capturar la pantalla");
        finish();
    }
}
