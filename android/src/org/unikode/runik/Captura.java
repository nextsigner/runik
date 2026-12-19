package org.unikode.runik;

import android.Manifest;
import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.content.pm.ServiceInfo;
import android.hardware.display.DisplayManager;
import android.hardware.display.VirtualDisplay;
import android.media.projection.MediaProjection;
import android.media.projection.MediaProjectionManager;
import android.os.Build;
import android.os.Handler;
import android.os.IBinder;
import android.os.Looper;
import android.util.Log;
import android.view.Surface;

// Captura de la pantalla para el plugin runik-stream-plugin. Está acá porque Android exige una
// Activity, un servicio en primer plano y permisos del manifiesto, que un plugin no puede traer.
// El plugin la usa por JNI: no cambiar las firmas. Orden:
//   pedir() -> estado() hasta LISTA -> mostrar(superficie) -> ... -> terminar()
// Una clase por cada ranura de Runik, porque cada una corre en su proceso.
public class Captura extends Service
{
    public static class Inst2 extends Captura { }
    public static class Inst3 extends Captura { }

    private static final String TAG = "RunikCaptura";
    private static final String CANAL = "runik_captura";
    private static final int NUMERO = 7302;
    private static final String PARAR = "org.unikode.runik.captura.PARAR";
    private static final String OCULTAR = "org.unikode.runik.captura.OCULTAR";

    private static final int NADA = 0;
    private static final int PIDIENDO = 1;
    private static final int LISTA = 2;
    private static final int FALLO = 3;       // ver error()
    private static final int CORTADA = 4;     // la cortó Android, por ejemplo al bloquear la pantalla
    private static final int DETENIDA = 5;    // con el botón de la notificación

    // Uno por proceso
    private static int estado = NADA;
    private static String error = "";
    private static boolean oculta = false;
    private static MediaProjection proyeccion;
    private static VirtualDisplay pantalla;
    private static String actividad;

    private MediaProjection mia;              // la de este servicio

    // ---------- Para el plugin ----------

    public static synchronized void pedir(Context ctx)
    {
        soltar();
        estado = PIDIENDO;
        error = "";
        oculta = false;
        actividad = ctx.getClass().getName();
        try {
            Intent i = new Intent(ctx, ctx instanceof RunikInstancia2 ? CapturaPermiso.Inst2.class
                                     : ctx instanceof RunikInstancia3 ? CapturaPermiso.Inst3.class
                                                                      : CapturaPermiso.class);
            i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            ctx.startActivity(i);
        } catch (Throwable e) {
            fallar("No se pudo pedir permiso para capturar la pantalla");
        }
    }

    public static synchronized int estado() { return estado; }
    public static synchronized String error() { return error; }
    public static synchronized boolean oculta() { return oculta; }
    public static synchronized MediaProjection proyeccion() { return proyeccion; }

    public static void ocultar(Context ctx, boolean si)
    {
        synchronized (Captura.class) {
            if (oculta == si)
                return;
            oculta = si;
            if (estado != LISTA)
                return;
        }
        try {
            ((NotificationManager) ctx.getSystemService(Context.NOTIFICATION_SERVICE)).notify(NUMERO, notificacion(ctx));
        } catch (Throwable e) {
            Log.w(TAG, "ocultar: " + e);
        }
    }

    // Empieza a dibujar la pantalla en la superficie. Devuelve null, o el error.
    public static synchronized String mostrar(Surface s, int ancho, int alto, int densidad)
    {
        if (proyeccion == null)
            return "No hay permiso para capturar la pantalla";
        try {
            pantalla = proyeccion.createVirtualDisplay("Runik", ancho, alto, densidad,
                    DisplayManager.VIRTUAL_DISPLAY_FLAG_AUTO_MIRROR, s, null, null);
            return pantalla == null ? "No se pudo capturar la pantalla" : null;
        } catch (Throwable e) {
            Log.e(TAG, "mostrar: " + e);
            return "No se pudo capturar la pantalla. " + e.getMessage();
        }
    }

    public static void terminar(Context ctx)
    {
        synchronized (Captura.class) {
            soltar();
            estado = NADA;
        }
        try {
            ctx.stopService(new Intent(ctx, clase(ctx)));
        } catch (Throwable e) {
            Log.w(TAG, "terminar: " + e);
        }
    }

    // ---------- Adentro de Runik ----------

    static synchronized void fallar(String e)
    {
        error = e;
        estado = FALLO;
    }

    static void empezar(Context ctx, int respuesta, Intent datos)
    {
        synchronized (Captura.class) {
            if (estado != PIDIENDO)
                return;      // la app ya canceló
        }
        try {
            Intent i = new Intent(ctx, clase(ctx));
            i.putExtra("respuesta", respuesta);
            i.putExtra("datos", datos);
            ctx.startForegroundService(i);
        } catch (Throwable e) {
            Log.e(TAG, "empezar: " + e);
            fallar("No se pudo iniciar la captura de pantalla");
        }
    }

    private static Class<?> clase(Context ctx)
    {
        if (ctx instanceof RunikInstancia2 || ctx instanceof CapturaPermiso.Inst2 || ctx instanceof Inst2)
            return Inst2.class;
        if (ctx instanceof RunikInstancia3 || ctx instanceof CapturaPermiso.Inst3 || ctx instanceof Inst3)
            return Inst3.class;
        return Captura.class;
    }

    private static synchronized void soltar()
    {
        MediaProjection p = proyeccion;
        proyeccion = null;
        if (pantalla != null)
            pantalla.release();
        pantalla = null;
        if (p != null) {
            try {
                p.stop();
            } catch (Throwable e) {
                Log.w(TAG, "soltar: " + e);
            }
        }
    }

    private static synchronized void cortar(int motivo)
    {
        if (estado == LISTA || estado == PIDIENDO)
            estado = motivo;
        soltar();
    }

    private static PendingIntent orden(Context ctx, String accion, int numero)
    {
        Intent i = new Intent(ctx, clase(ctx));
        i.setAction(accion);
        return PendingIntent.getService(ctx, numero, i, PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE);
    }

    private static Notification notificacion(Context ctx)
    {
        NotificationManager nm = (NotificationManager) ctx.getSystemService(Context.NOTIFICATION_SERVICE);
        nm.createNotificationChannel(new NotificationChannel(CANAL, "Transmisión de la pantalla",
                                                             NotificationManager.IMPORTANCE_LOW));
        boolean o;
        String a;
        synchronized (Captura.class) {
            o = oculta;
            a = actividad;
        }
        Notification.Builder b = new Notification.Builder(ctx, CANAL)
                .setSmallIcon(android.R.drawable.presence_video_online)
                .setContentTitle("Runik")
                .setContentText(o ? "Pantalla oculta: se ve todo negro" : "Transmitiendo tu pantalla")
                .setOngoing(true)
                .addAction(new Notification.Action.Builder(null, o ? "MOSTRAR" : "OCULTAR", orden(ctx, OCULTAR, 1)).build())
                .addAction(new Notification.Action.Builder(null, "DETENER", orden(ctx, PARAR, 2)).build());
        if (a != null) {
            Intent volver = new Intent();
            volver.setClassName(ctx, a);
            volver.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_SINGLE_TOP);
            b.setContentIntent(PendingIntent.getActivity(ctx, 3, volver,
                    PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE));
        }
        return b.build();
    }

    private void alFrente()
    {
        Notification n = notificacion(this);
        if (Build.VERSION.SDK_INT < 29) {
            startForeground(NUMERO, n);
            return;
        }
        int tipo = ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PROJECTION;
        // Con este tipo el micrófono sigue funcionando cuando se pasa a otra aplicación
        if (Build.VERSION.SDK_INT >= 30
                && checkSelfPermission(Manifest.permission.RECORD_AUDIO) == PackageManager.PERMISSION_GRANTED) {
            try {
                startForeground(NUMERO, n, tipo | ServiceInfo.FOREGROUND_SERVICE_TYPE_MICROPHONE);
                return;
            } catch (Throwable e) {
                Log.w(TAG, "Sin micrófono en segundo plano: " + e);
            }
        }
        startForeground(NUMERO, n, tipo);
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId)
    {
        String accion = intent == null ? null : intent.getAction();
        if (PARAR.equals(accion)) {
            cortar(DETENIDA);
            stopSelf();
            return START_NOT_STICKY;
        }
        if (OCULTAR.equals(accion)) {
            if (estado() == LISTA)
                ocultar(this, !oculta());
            else
                stopSelf();
            return START_NOT_STICKY;
        }
        try {
            alFrente();
            Intent datos = intent.getParcelableExtra("datos");
            MediaProjectionManager m = (MediaProjectionManager) getSystemService(Context.MEDIA_PROJECTION_SERVICE);
            final MediaProjection p = m.getMediaProjection(intent.getIntExtra("respuesta", 0), datos);
            p.registerCallback(new MediaProjection.Callback() {
                @Override
                public void onStop()
                {
                    synchronized (Captura.class) {
                        if (p != proyeccion)
                            return;      // la paramos nosotros
                    }
                    cortar(CORTADA);
                    stopSelf();
                }
            }, new Handler(Looper.getMainLooper()));
            synchronized (Captura.class) {
                if (estado == PIDIENDO) {
                    proyeccion = p;
                    mia = p;
                    estado = LISTA;
                    return START_NOT_STICKY;
                }
            }
            p.stop();        // la app canceló mientras tanto
            stopSelf();
        } catch (Throwable e) {
            Log.e(TAG, "onStartCommand: " + e);
            fallar("No se pudo iniciar la captura de pantalla");
            stopSelf();
        }
        return START_NOT_STICKY;
    }

    // Runik se cerró desde la lista de apps recientes
    @Override
    public void onTaskRemoved(Intent rootIntent)
    {
        cortar(CORTADA);
        stopSelf();
    }

    @Override
    public void onDestroy()
    {
        // Si ya se pidió otra captura, no tocarla
        synchronized (Captura.class) {
            if (mia != null && mia == proyeccion)
                cortar(CORTADA);
        }
        super.onDestroy();
    }

    @Override
    public IBinder onBind(Intent intent) { return null; }
}
