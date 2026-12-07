package org.unikode.runik;

import android.content.Context;
import android.media.AudioAttributes;
import android.os.Build;
import android.os.VibrationAttributes;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.os.VibratorManager;
import android.util.Log;

// Vibración para las apps QML de Runik (objeto "dispositivo", ver DISPOSITIVO.md).
// Se llama desde dispositivo.cpp. Prueba de la forma más nueva a la más vieja
// y deja en el log (etiqueta "RunikVibrador") qué pasó.
public class Vibrador
{
    private static final String TAG = "RunikVibrador";

    private static Vibrator vibrador(Context ctx)
    {
        try {
            if (Build.VERSION.SDK_INT >= 31) {
                VibratorManager vm = (VibratorManager) ctx.getSystemService(Context.VIBRATOR_MANAGER_SERVICE);
                if (vm != null)
                    return vm.getDefaultVibrator();
            }
        } catch (Throwable e) {
            Log.w(TAG, "VibratorManager: " + e);
        }
        return (Vibrator) ctx.getSystemService(Context.VIBRATOR_SERVICE);
    }

    // patron: espera, vibra, espera, vibra... en milisegundos
    public static void vibrar(Context ctx, long[] patron)
    {
        if (ctx == null || patron == null || patron.length == 0)
            return;
        Vibrator v = vibrador(ctx);
        if (v == null) {
            Log.w(TAG, "No hay servicio de vibración");
            return;
        }
        if (!v.hasVibrator()) {
            Log.w(TAG, "El equipo dice que no tiene vibrador");
            return;
        }
        // 1) Android 13+: atributos de vibración de alarma
        if (Build.VERSION.SDK_INT >= 33) {
            try {
                VibrationEffect ef = VibrationEffect.createWaveform(patron, -1);
                VibrationAttributes va = new VibrationAttributes.Builder()
                        .setUsage(VibrationAttributes.USAGE_ALARM).build();
                v.vibrate(ef, va);
                Log.d(TAG, "vibrar (alarma, API 33+) " + patron.length + " pasos");
                return;
            } catch (Throwable e) {
                Log.w(TAG, "vibrate VibrationAttributes: " + e);
            }
        }
        // 2) Android 8+: AudioAttributes de alarma
        if (Build.VERSION.SDK_INT >= 26) {
            try {
                VibrationEffect ef = VibrationEffect.createWaveform(patron, -1);
                AudioAttributes aa = new AudioAttributes.Builder()
                        .setUsage(AudioAttributes.USAGE_ALARM).build();
                v.vibrate(ef, aa);
                Log.d(TAG, "vibrar (alarma, API 26+)");
                return;
            } catch (Throwable e) {
                Log.w(TAG, "vibrate AudioAttributes: " + e);
            }
            try {
                v.vibrate(VibrationEffect.createWaveform(patron, -1));
                Log.d(TAG, "vibrar (simple, API 26+)");
                return;
            } catch (Throwable e) {
                Log.w(TAG, "vibrate VibrationEffect: " + e);
            }
        }
        // 3) Viejo
        try {
            v.vibrate(patron, -1);
            Log.d(TAG, "vibrar (viejo)");
        } catch (Throwable e) {
            Log.e(TAG, "No se pudo vibrar: " + e);
        }
    }

    public static void cancelar(Context ctx)
    {
        try {
            Vibrator v = vibrador(ctx);
            if (v != null)
                v.cancel();
        } catch (Throwable e) {
            Log.w(TAG, "cancelar: " + e);
        }
    }
}
