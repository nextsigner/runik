package org.unikode.runik;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.content.pm.ServiceInfo;
import android.os.Build;
import android.os.IBinder;
import android.os.PowerManager;
import android.util.Log;

// Mantiene funcionando una app QML con la pantalla bloqueada (por ejemplo movete, que dicta
// la rutina con texto a voz). Sin esto Android duerme el procesador y congela a Runik: los
// Timer se frenan y la app se queda callada.
// Es un servicio en primer plano (con su notificación) más un WakeLock parcial.
// Se usa desde QML con dispositivo.segundoPlano(true, "texto"): ver DISPOSITIVO.md
// Cada ranura de Runik corre en su propio proceso, por eso hay una clase para cada una.
public class SegundoPlano extends Service
{
    public static class Inst2 extends SegundoPlano { }
    public static class Inst3 extends SegundoPlano { }

    private static final String TAG = "RunikSegundoPlano";
    private static final String CANAL = "runik_segundo_plano";
    private static final String PARAR = "org.unikode.runik.PARAR";
    // Por si una app se olvida de apagarlo: el WakeLock se suelta solo a las 4 horas
    private static final long MAXIMO_MS = 4L * 60L * 60L * 1000L;

    private static boolean activo = false;   // uno por proceso

    private PowerManager.WakeLock wakeLock = null;

    private static Class<?> clase(Context ctx)
    {
        if (ctx instanceof RunikInstancia2) return Inst2.class;
        if (ctx instanceof RunikInstancia3) return Inst3.class;
        return SegundoPlano.class;
    }

    // Se llama desde dispositivo.cpp, con la app a la vista
    public static void iniciar(Context ctx, String texto)
    {
        try {
            Intent it = new Intent(ctx, clase(ctx));
            it.putExtra("texto", texto);
            it.putExtra("actividad", ctx.getClass().getName());
            ctx.startForegroundService(it);
            activo = true;
        } catch (Throwable e) {
            Log.e(TAG, "No se pudo iniciar: " + e);
        }
    }

    public static void detener(Context ctx)
    {
        if (!activo) return;
        activo = false;
        Intent it = new Intent(ctx, clase(ctx));
        try {
            // Se para desde adentro: si se usara stopService antes de que el servicio
            // llegue a mostrar su notificación, Android cerraría Runik.
            it.setAction(PARAR);
            ctx.startService(it);
        } catch (Throwable e) {
            Log.w(TAG, "detener: " + e);
            ctx.stopService(it);
        }
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId)
    {
        try {
            Notification n = notificacion(intent);
            if (Build.VERSION.SDK_INT >= 29)
                startForeground(7301, n, ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PLAYBACK);
            else
                startForeground(7301, n);
        } catch (Throwable e) {
            Log.e(TAG, "startForeground: " + e);
        }
        if (intent == null || PARAR.equals(intent.getAction())) {
            soltar();
            stopForeground(true);
            stopSelf();
            return START_NOT_STICKY;
        }
        if (wakeLock == null) {
            PowerManager pm = (PowerManager) getSystemService(Context.POWER_SERVICE);
            wakeLock = pm.newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "runik:segundoPlano");
            wakeLock.setReferenceCounted(false);
        }
        wakeLock.acquire(MAXIMO_MS);
        Log.d(TAG, "activo");
        return START_NOT_STICKY;
    }

    private Notification notificacion(Intent intent)
    {
        NotificationManager nm = (NotificationManager) getSystemService(Context.NOTIFICATION_SERVICE);
        // Importancia baja: no suena ni vibra
        nm.createNotificationChannel(new NotificationChannel(CANAL, "Apps funcionando con la pantalla bloqueada",
                                                             NotificationManager.IMPORTANCE_LOW));
        String texto = intent != null ? intent.getStringExtra("texto") : null;
        Notification.Builder b = new Notification.Builder(this, CANAL)
                .setSmallIcon(android.R.drawable.ic_media_play)
                .setContentTitle("Runik")
                .setContentText(texto == null || texto.isEmpty() ? "Funcionando" : texto)
                .setOngoing(true);
        String actividad = intent != null ? intent.getStringExtra("actividad") : null;
        if (actividad != null) {
            Intent volver = new Intent();
            volver.setClassName(this, actividad);
            volver.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_SINGLE_TOP);
            b.setContentIntent(PendingIntent.getActivity(this, 0, volver,
                    PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE));
        }
        return b.build();
    }

    private void soltar()
    {
        if (wakeLock != null && wakeLock.isHeld()) wakeLock.release();
    }

    // Runik se cerró desde la lista de apps recientes
    @Override
    public void onTaskRemoved(Intent rootIntent)
    {
        activo = false;
        soltar();
        stopSelf();
    }

    @Override
    public void onDestroy()
    {
        activo = false;
        soltar();
        super.onDestroy();
    }

    @Override
    public IBinder onBind(Intent intent) { return null; }
}
