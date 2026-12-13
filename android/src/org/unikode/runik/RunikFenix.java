package org.unikode.runik;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.os.Bundle;

// Reinicio de Runik con parámetros (patrón "ProcessPhoenix").
//
// Qt no se puede volver a iniciar dentro del mismo proceso de Android, así que:
//  1. reiniciar() abre esta actividad, que corre en OTRO proceso (":fenix",
//     ver AndroidManifest.xml), y termina el proceso de Runik.
//  2. Esta actividad mata lo que quede del proceso viejo, abre Runik de nuevo
//     con el extra "runik_param" (lo lee getRunikLaunchParameter() en QML) y se
//     cierra ella misma.
// Como esta actividad está en primer plano cuando abre Runik, Android no la
// bloquea (al contrario de AlarmManager, que en Android 10+ puede bloquearse).
public class RunikFenix extends Activity
{
    private static final String EXTRA_PID = "runik_pid_viejo";
    private static final String EXTRA_PARAM = "runik_param";

    public static void reiniciar(Context ctx, String param)
    {
        Intent i = new Intent(ctx, RunikFenix.class);
        i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        i.putExtra(EXTRA_PID, android.os.Process.myPid());
        i.putExtra(EXTRA_PARAM, param == null ? "" : param);
        ctx.startActivity(i);
        Runtime.getRuntime().exit(0);
    }

    @Override
    protected void onCreate(Bundle savedInstanceState)
    {
        super.onCreate(savedInstanceState);
        int pid = getIntent().getIntExtra(EXTRA_PID, -1);
        if (pid > 0 && pid != android.os.Process.myPid())
            android.os.Process.killProcess(pid);

        String param = getIntent().getStringExtra(EXTRA_PARAM);
        Intent abrir = getPackageManager().getLaunchIntentForPackage(getPackageName());
        if (abrir != null) {
            abrir.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TASK);
            if (param != null && !param.isEmpty())
                abrir.putExtra(EXTRA_PARAM, param);
            startActivity(abrir);
        }
        finish();
        Runtime.getRuntime().exit(0);
    }
}
